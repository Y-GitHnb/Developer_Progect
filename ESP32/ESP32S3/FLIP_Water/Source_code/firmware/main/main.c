#include "control.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gravity.h"
#include "nvs_flash.h"
#include <math.h>

#define BUTTON GPIO_NUM_0
static const char *TAG = "FluidBox";
static const uint8_t levels[] = {5, 9, 14, 20};

static nvs_handle_t load_settings(settings_t *s) {
    nvs_handle_t handle;
    esp_err_t err = nvs_flash_init();
    if (err == ESP_OK) err = nvs_open("fluidbox", NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Settings disabled: %s", esp_err_to_name(err));
        return 0;
    }
    settings_t saved;
    size_t size = sizeof(saved);
    if (nvs_get_blob(handle, "v2", &saved, &size) == ESP_OK && size == sizeof(saved) &&
        settings_valid(saved))
        *s = saved;
    return handle;
}

void app_main(void) {
    gpio_config_t key = {
        .pin_bit_mask = 1ULL << BUTTON, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&key));
    settings_t s = {OCEAN, 0, 2};
    nvs_handle_t nvs = load_settings(&s);
    gravity_init();
    ESP_ERROR_CHECK(gravity_sensor_start());
    sim_start();
    button_t button = {0};
    taps_t taps = {0};
    unsigned sample = 0, calibration = 0;
    float ox = 0, oy = 0, shake = 0, anchor_x = 0, anchor_y = 0;
    bool dirty = false;
    uint32_t changed = 0, active = 0, key_time = 0;
    ESP_LOGI(TAG, "mode=%u palette=%u limit=%u", s.mode, s.palette, levels[s.brightness]);
    while (1) {
        uint32_t now = esp_timer_get_time() / 1000;
        bool down = !gpio_get_level(BUTTON);
        action_t action = button_read(&button, down, now);
        if (down) {
            key_time = active = now;
            taps = (taps_t){0};
        }
        gravity_xy_t g = gravity_get();
        if (g.valid && sample != g.sample) {
            sample = g.sample;
            // Only calibrate if held flat and still for the entire first second.
            if (calibration < 50) {
                if (g.impulse > .06f || hypotf(g.gx, g.gy) > .10f) {
                    calibration = 51;
                    ox = oy = 0;
                } else {
                    ox += g.gx / 50;
                    oy += g.gy / 50;
                    ++calibration;
                }
            }
            if (g.impulse > .07f || hypotf(g.gx - anchor_x, g.gy - anchor_y) > .055f) {
                active = now;
                anchor_x = g.gx;
                anchor_y = g.gy;
            }
            shake = fmaxf(shake * .89f, fminf(1, fmaxf(0, (g.impulse - .08f) * 1.6f)));
            if (now - key_time > 800 && double_tap(&taps, g.impulse, now) && action == NO_EVENT)
                action = NEXT_MODE;
        }
        if (action != NO_EVENT) {
            apply_action(&s, action);
            changed = active = now;
            dirty = true;
            ESP_LOGI(TAG, "mode=%u palette=%u limit=%u", s.mode, s.palette, levels[s.brightness]);
        }
        if (dirty && nvs && now - changed >= 3000) {
            esp_err_t err = nvs_set_blob(nvs, "v2", &s, sizeof(s));
            if (err == ESP_OK) err = nvs_commit(nvs);
            if (err != ESP_OK) ESP_LOGW(TAG, "Save failed: %s", esp_err_to_name(err));
            dirty = false;
        }
        float gx = g.gx - (calibration == 50 ? ox : 0), gy = g.gy - (calibration == 50 ? oy : 0);
        if (hypotf(gx, gy) < .025f) gx = gy = 0;
        uint32_t idle = now - active;
        frame_input_t in = {.settings = s,
                            .gx = gx,
                            .gy = gy,
                            .shake = shake,
                            .limit = idle >= 120000  ? 0
                                     : idle >= 30000 ? 3
                                                     : levels[s.brightness]};
        sim_update(in);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
