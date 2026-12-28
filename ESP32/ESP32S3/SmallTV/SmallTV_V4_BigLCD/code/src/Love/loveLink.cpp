#include "Board/diagnostics.h"
#include "loveLink.h"
#include <mqtt_client.h>
#include <atomic>
#include <time.h>
#include "mqttSecrets.h"
#include "loveConfig.h"

using namespace LoveConfig;

extern const char rootCA[] asm("_binary_src_Love_emqxsl_ca_crt_start");

static esp_mqtt_client_handle_t client;
static QueueHandle_t inbox, outgoing;
// The low bit selects side B. Give each change a new number, even A -> B -> A,
// so a late callback from the previous connection cannot make it ready again.
static std::atomic<uint32_t> requested{0}, subscribed{0};
static uint32_t active; // Changed only between MQTT client lifetimes.
static char tx[64], rx[64], clientName[32];

bool linkReady()
{
	const uint32_t session = subscribed.load();
	return session != 0 && session == requested.load();
}

void selectLinkSide(bool sideB)
{
	// Only the UI writes requested. The network task owns client teardown.
	const uint32_t current = requested.load();
	if (current && bool(current & 1) == sideB)
		return;
	const uint32_t next = current + 1;
	requested.store(current && next ? next : 2u + unsigned(sideB));
}

// Keep the six-byte v3 format for existing messages. Only pet snapshots carry a body.
bool sendSignal(Signal kind, uint32_t id)
{
	const Packet p{kind, id};
	return linkReady() && outgoing && xQueueSend(outgoing, &p, 0) == pdTRUE;
}

bool sendPet(const Pet::Record &record,uint32_t action)
{
	const Packet p{PetSync,action,record};
	return linkReady() && outgoing && xQueueSend(outgoing,&p,0)==pdTRUE;
}

static bool publish(const Packet &p)
{
	if (!linkReady() || esp_mqtt_client_get_outbox_size(client) > 512)
		return false;
	const uint32_t id=p.id;
	uint8_t data[6+sizeof(Pet::Record)]={uint8_t(p.kind>=PetSync ? 4:3), p.kind,
		uint8_t(id>>24),uint8_t(id>>16),uint8_t(id>>8),uint8_t(id)};
	const bool sync=p.kind==PetSync;
	if(sync)memcpy(data+6,&p.record,sizeof(p.record)); // v4 counters little-endian, both ESP32
	return esp_mqtt_client_enqueue(client,tx,(char *)data,sync?sizeof(data):6,0,0,true)>=0;
}

bool receiveSignal(Packet &p)
{
	return linkReady() && inbox && xQueueReceive(inbox, &p, 0) == pdTRUE;
}

// MQTT task never touches the display, LEDs or settings.
static void onEvent(void *, esp_event_base_t, int32_t event, void *arg)
{
	auto e = static_cast<esp_mqtt_event_handle_t>(arg);
	switch (event)
	{
	case MQTT_EVENT_ERROR:
		if (e->error_handle)
			TV_LOG("[TV] type=%d tls=0x%x verify=0x%x connack=%d\n",
						  e->error_handle->error_type, e->error_handle->esp_tls_last_esp_err,
						  e->error_handle->esp_tls_cert_verify_flags, e->error_handle->connect_return_code);
		break;
	case MQTT_EVENT_CONNECTED:
		esp_mqtt_client_subscribe(client, rx, 0);
		break;
	case MQTT_EVENT_SUBSCRIBED:
		subscribed.store(active);
		TV_LOG("[TV] subscribed %s\n", rx);
		break;
	case MQTT_EVENT_DISCONNECTED:
		subscribed.store(0);
		TV_LOG("[TV] disconnected\n");
		break;
	case MQTT_EVENT_DATA:
	{
		if (e->retain || e->data_len < 6 || e->total_data_len != e->data_len ||
			e->topic_len != int(strlen(rx)) || memcmp(rx, e->topic, e->topic_len))
			return;
		auto d = reinterpret_cast<const uint8_t *>(e->data);
		if (d[1]>=WireEnd || d[0]!=(d[1]>=PetSync?4:3) ||
			e->data_len!=int(d[1]==PetSync?6+sizeof(Pet::Record):6))
			return;
		Packet p{Signal(d[1]), (uint32_t(d[2]) << 24) | (d[3] << 16) | (d[4] << 8) | d[5]};
		if(p.kind==PetSync){
			memcpy(&p.record,d+6,sizeof(p.record));
			if(!p.record.valid() || p.id>Pet::ActionsCount)return;
		}
		xQueueSend(inbox, &p, 0);
		break;
	}
	}
}

void startLink(bool sideB)
{
	inbox = xQueueCreate(12, sizeof(Packet));
	outgoing = xQueueCreate(12, sizeof(Packet));
	if (!inbox || !outgoing)
	{
		TV_LOG("[TV] MQTT queues unavailable\n");
		return;
	}
	selectLinkSide(sideB);
	TV_LOG("[TV] waiting for UTC before TLS\n");
}

static bool openClient()
{
	const bool sideB = active & 1;
	snprintf(tx, sizeof(tx), "%s/%c", pairName, sideB ? 'B' : 'A');
	snprintf(rx, sizeof(rx), "%s/%c", pairName, sideB ? 'A' : 'B');
	snprintf(clientName, sizeof(clientName), "TV-%012llX", ESP.getEfuseMac());
	esp_mqtt_client_config_t cfg{};
	cfg.uri = brokerUri;
	cfg.client_id = clientName;
	cfg.reconnect_timeout_ms = retryMs;
	cfg.keepalive = keepAliveSeconds;
	cfg.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
	cfg.username = mqttUser;
	cfg.password = mqttPassword;
	cfg.cert_pem = rootCA;
	client = esp_mqtt_client_init(&cfg);
	if (!client)
		return false;
	if (esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, onEvent, nullptr) == ESP_OK &&
		esp_mqtt_client_start(client) == ESP_OK)
		return true;
	esp_mqtt_client_destroy(client);
	client = nullptr;
	return false;
}

void serviceLink()
{
	static uint32_t retryAt;
	const uint32_t target = requested.load();
	if (!target || !inbox || !outgoing)
		return;
	if (target != active)
	{
		// Stop the old producer before clearing queues or changing its topics.
		// MQTT may wait for network I/O here, never on the display task.
		if (client)
		{
			esp_mqtt_client_stop(client);
			esp_mqtt_client_destroy(client);
			client = nullptr;
		}
		subscribed.store(0);
		xQueueReset(inbox);
		xQueueReset(outgoing);
		active = requested.load();
		retryAt = 0;
		TV_LOG("[TV] active side %c\n", active & 1 ? 'B' : 'A');
	}
	if (client)
	{
		Packet p;
		for (int i = 0; i < 4 && xQueueReceive(outgoing, &p, 0) == pdTRUE; ++i)
			if (!publish(p))
				TV_LOG("[TV] outgoing packet dropped\n");
		return;
	}
	if (time(nullptr) < 1704067200 || (retryAt && int32_t(millis() - retryAt) < 0))
		return;
	retryAt = millis() + retryMs;
	if (!openClient())
		TV_LOG("[TV] MQTT start failed\n");
}
