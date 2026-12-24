#include "loveLink.h"
#include <mqtt_client.h>
#include <atomic>
#include <time.h>
#include "../../include/mqttSecrets.h"
#include "loveConfig.h"

using namespace LoveConfig;

extern const char rootCA[] asm("_binary_test_emqxsl_ca_crt_start");

static esp_mqtt_client_handle_t client;
static QueueHandle_t inbox;
static std::atomic<bool> ready(false);
static char tx[64], rx[64], clientName[32];

bool linkReady() { return ready.load(); }

// Fixed 6-byte wire format: version, signal and big-endian correlation ID.
bool sendSignal(Signal kind, uint32_t id)
{
	if (!linkReady() || esp_mqtt_client_get_outbox_size(client) > 512)
		return false;
	uint8_t data[] = {3, kind, uint8_t(id >> 24), uint8_t(id >> 16), uint8_t(id >> 8), uint8_t(id)};
	return esp_mqtt_client_enqueue(client, tx, (char *)data, sizeof(data), 0, 0, true) >= 0;
}

bool receiveSignal(Packet &p)
{
	return inbox && xQueueReceive(inbox, &p, 0) == pdTRUE;
}

// MQTT task never touches the display, LEDs or settings.
static void onEvent(void *, esp_event_base_t, int32_t event, void *arg)
{
	auto e = static_cast<esp_mqtt_event_handle_t>(arg);
	switch (event)
	{
	case MQTT_EVENT_ERROR:
		if (e->error_handle)
			Serial.printf("[TV] type=%d tls=0x%x verify=0x%x connack=%d\n",
						  e->error_handle->error_type, e->error_handle->esp_tls_last_esp_err,
						  e->error_handle->esp_tls_cert_verify_flags, e->error_handle->connect_return_code);
		break;
	case MQTT_EVENT_CONNECTED:
		esp_mqtt_client_subscribe(client, rx, 0);
		break;
	case MQTT_EVENT_SUBSCRIBED:
		ready = true;
		Serial.printf("[TV] subscribed %s\n", rx);
		break;
	case MQTT_EVENT_DISCONNECTED:
		ready = false;
		Serial.println("[TV] disconnected");
		break;
	case MQTT_EVENT_DATA:
	{
		if (e->retain || e->data_len != 6 || e->total_data_len != 6 ||
			e->topic_len != strlen(rx) || memcmp(rx, e->topic, e->topic_len))
			return;
		auto d = reinterpret_cast<const uint8_t *>(e->data);
		if (d[0] != 3 || d[1] >= SignalEnd)
			return;
		Packet p{Signal(d[1]), (uint32_t(d[2]) << 24) | (d[3] << 16) | (d[4] << 8) | d[5]};
		xQueueSend(inbox, &p, 0);
		break;
	}
	}
}

void startLink(bool sideB)
{
	snprintf(tx, sizeof(tx), "%s/%c", pairName, sideB ? 'B' : 'A');
	snprintf(rx, sizeof(rx), "%s/%c", pairName, sideB ? 'A' : 'B');
	snprintf(clientName, sizeof(clientName), "TV-%012llX", ESP.getEfuseMac());
	inbox = xQueueCreate(12, sizeof(Packet));
	if (!inbox)
		return;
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
		return;
	esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, onEvent, nullptr);
	Serial.println("[TV] waiting for UTC before TLS");
}

void serviceLink()
{
	static bool started;
	static uint32_t retryAt;
	if (started || !client || time(nullptr) < 1704067200)
		return;
	if (retryAt && int32_t(millis() - retryAt) < 0)
		return;
	retryAt = millis() + retryMs;
	started = esp_mqtt_client_start(client) == ESP_OK;
	if (!started)
		Serial.println("[TV] MQTT start failed");
}
