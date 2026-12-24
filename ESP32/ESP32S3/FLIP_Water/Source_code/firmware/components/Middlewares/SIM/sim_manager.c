#include "sim_manager.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "fire_sim.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "panel_config.h"
#include "rgb.h"
#include "water_sim.h"

static QueueHandle_t inputs;

static void render(void *arg) {
    FlipFluid *fluid = arg;
    frame_input_t in;
    xQueuePeek(inputs, &in, portMAX_DELAY);
    rgb_init();
    int pressure = 10;
    int64_t next = esp_timer_get_time(), peak = 0;
    unsigned count = 0;
    for (;;) {
        xQueuePeek(inputs, &in, 0);
        if (!in.limit) {
            rgb_clear();
            do {
                vTaskDelay(pdMS_TO_TICKS(50));
                xQueuePeek(inputs, &in, 0);
            } while (!in.limit);
            next = esp_timer_get_time();
        }
        int64_t start = esp_timer_get_time();
        rgb_set_limit(in.limit);
        if (in.settings.mode == FIRE)
            fire_frame(in, start / 1000);
        else
            water_frame(fluid, in, pressure);
        rgb_show();
        int64_t elapsed = esp_timer_get_time() - start;
        if (elapsed > peak) peak = elapsed;
        if (++count == 60) {
            if (peak > 33000 && pressure > 6)
                --pressure;
            else if (peak < 22000 && pressure < 16)
                ++pressure;
            ESP_LOGD("fluid", "peak %ld us, pressure %d, stack %u", (long)peak, pressure,
                     (unsigned)uxTaskGetStackHighWaterMark(NULL));
            count = 0;
            peak = 0;
        }
        // Accumulate fractional ticks to avoid 30 ms frames at 100 Hz.
        next += 1000000 / 30;
        int64_t now = esp_timer_get_time();
        if (next < now) next = now;
        vTaskDelay(1 + (next - now) * configTICK_RATE_HZ / 1000000);
    }
}

void sim_start(void) {
    FlipFluid *fluid = flip_create(1, 1, PANEL_WIDTH, .6f);
    inputs = xQueueCreate(1, sizeof(frame_input_t));
    if (!fluid || !inputs ||
        xTaskCreatePinnedToCore(render, "fluid", 8192, fluid, 5, NULL, 1) != pdPASS) {
        if (fluid) flip_destroy(fluid);
        if (inputs) vQueueDelete(inputs);
        inputs = NULL;
        ESP_LOGE("fluid", "Cannot allocate simulation");
    }
}

void sim_update(frame_input_t in) {
    if (inputs) xQueueOverwrite(inputs, &in);
}
