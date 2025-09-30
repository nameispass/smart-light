/*
   This example code is in the Public Domain (or CC0 licensed, at your option.)
   LED: nhấn nút -> bật/tắt với hiệu ứng fade (sáng dần/tối dần).
*/

#include <stdio.h>
#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "iot_button.h"
#include "light_driver.h"

#include DEVELOPMENT_BOARD
#include "app_priv.h"

#define TAG "app_driver"

// ==== Tham số fade điều chỉnh tại đây ====
#define FADE_STEP_PERCENT   3      // % mỗi bước (2–5 mượt)
#define FADE_DELAY_MS       25     // ms giữa các bước (15–40ms)
// =========================================

static bool g_output_state = false;   // mặc định TẮT cho hợp lý với fade
static int  g_brightness   = 0;       // % hiện tại (0–100)

typedef struct {
    bool target_on;
} fade_cmd_t;

static QueueHandle_t s_fade_queue = NULL;
static TaskHandle_t  s_fade_task  = NULL;

// ---------------- Button callback ----------------
static void push_btn_cb(void *arg)
{
    // Đảo trạng thái mong muốn
    bool next = !g_output_state;
    fade_cmd_t cmd = { .target_on = next };
    if (s_fade_queue) {
        // gửi non-blocking, nếu đầy thì bỏ lệnh
        xQueueSend(s_fade_queue, &cmd, 0);
    }
}

// ---------------- Fade Task ----------------
static void fade_task(void *param)
{
    fade_cmd_t cmd;
    for (;;) {
        if (xQueueReceive(s_fade_queue, &cmd, portMAX_DELAY) == pdTRUE) {
            // Nếu có nhiều lệnh dồn, lấy lệnh MỚI NHẤT để tránh fade thừa
            while (xQueueReceive(s_fade_queue, &cmd, 0) == pdTRUE) {
                // rút hết để giữ cmd cuối
            }

            if (cmd.target_on) {
                // BẬT: bật công tắc trước, rồi tăng sáng dần lên 100%
                light_driver_set_switch(true);
                const int target = 100;

                while (g_brightness < target) {
                    // Nếu có lệnh mới, ngắt fade để xử lý hướng mới
                    fade_cmd_t new_cmd;
                    if (xQueueReceive(s_fade_queue, &new_cmd, 0) == pdTRUE) {
                        // đẩy lại để vòng ngoài xử lý
                        xQueueSendToFront(s_fade_queue, &new_cmd, 0);
                        break;
                    }
                    g_brightness += FADE_STEP_PERCENT;
                    if (g_brightness > target) g_brightness = target;
                    light_driver_set_value(g_brightness);
                    vTaskDelay(pdMS_TO_TICKS(FADE_DELAY_MS));
                }

                if (g_brightness >= 100) {
                    g_output_state = true;
                    ESP_LOGI(TAG, "Light ON (faded to 100%%)");
                }
            } else {
                // TẮT: giảm sáng dần về 0%, rồi tắt công tắc
                const int target = 0;

                while (g_brightness > target) {
                    fade_cmd_t new_cmd;
                    if (xQueueReceive(s_fade_queue, &new_cmd, 0) == pdTRUE) {
                        xQueueSendToFront(s_fade_queue, &new_cmd, 0);
                        break;
                    }
                    g_brightness -= FADE_STEP_PERCENT;
                    if (g_brightness < target) g_brightness = target;
                    light_driver_set_value(g_brightness);
                    vTaskDelay(pdMS_TO_TICKS(FADE_DELAY_MS));
                }

                if (g_brightness <= 0) {
                    light_driver_set_switch(false);
                    g_output_state = false;
                    ESP_LOGI(TAG, "Light OFF (faded to 0%%)");
                }
            }
        }
    }
}

// ---------------- Public APIs ----------------
void app_driver_init()
{
    /* Configure push button */
    button_config_t btn_cfg = {
        .type = BUTTON_TYPE_GPIO,
        .gpio_button_config = {
            .gpio_num     = LIGHT_BUTTON_GPIO,
            .active_level = LIGHT_BUTTON_ACTIVE_LEVEL,
        },
    };
    button_handle_t btn_handle = iot_button_create(&btn_cfg);
    if (btn_handle) {
        /* Register a callback for a button short press event */
        iot_button_register_cb(btn_handle, BUTTON_SINGLE_CLICK, push_btn_cb);
    }

    /**
     * @brief Light driver initialization
     */
    light_driver_config_t driver_config = {
        .gpio_red        = LIGHT_GPIO_RED,
        .gpio_green      = LIGHT_GPIO_GREEN,
        .gpio_blue       = LIGHT_GPIO_BLUE,
        .gpio_cold       = LIGHT_GPIO_COLD,
        .gpio_warm       = LIGHT_GPIO_WARM,
        .fade_period_ms  = LIGHT_FADE_PERIOD_MS,
        .blink_period_ms = LIGHT_BLINK_PERIOD_MS,
        .freq_hz         = LIGHT_FREQ_HZ,
        .clk_cfg         = LEDC_USE_APB_CLK,
        .duty_resolution = LEDC_TIMER_11_BIT,
    };
    ESP_ERROR_CHECK(light_driver_init(&driver_config));

    // Khởi tạo trạng thái TẮT + 0%
    light_driver_set_switch(false);
    light_driver_set_value(0);
    g_output_state = false;
    g_brightness   = 0;

    // Queue & Task cho fade
    s_fade_queue = xQueueCreate(4, sizeof(fade_cmd_t));
    configASSERT(s_fade_queue != NULL);
    xTaskCreate(fade_task, "fade_task", 3072, NULL, 5, &s_fade_task);

    ESP_LOGI(TAG, "Init done. Press button to toggle with fade.");
}

// BỎ IRAM_ATTR (không ISR-safe vì dùng log/driver)
int app_driver_set_state(bool state)
{
    // Nếu khác trạng thái hiện tại -> gửi lệnh để task xử lý fade
    if (state != g_output_state && s_fade_queue) {
        fade_cmd_t cmd = { .target_on = state };
        xQueueSend(s_fade_queue, &cmd, 0);
    }
    return ESP_OK;
}

bool app_driver_get_state(void)
{
    return g_output_state;
}
