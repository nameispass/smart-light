/*
   Public Domain / CC0
   Fade on/off bằng nút bấm: nhấn ngắn -> bật/tắt; đèn sáng/tối dần mượt.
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

// --- Tham số fade chỉnh tại đây ---
#define FADE_STEP_PERCENT     3       // mỗi bước tăng/giảm % (2-5 là mượt)
#define FADE_DELAY_MS         25      // delay giữa các bước (15–40 ms)
#define BRIGHTNESS_MAX        100
#define BRIGHTNESS_MIN        0
// -----------------------------------

typedef enum {
    CMD_TOGGLE = 1,
} app_cmd_t;

static bool g_output_state = false;        // mặc định đèn TẮT
static int  g_brightness    = 0;           // % hiện tại

static QueueHandle_t s_cmd_queue = NULL;

// ====== NÚT: nhấn ngắn -> gửi lệnh TOGGLE vào queue ======
static void push_btn_cb(void *arg)
{
    const app_cmd_t cmd = CMD_TOGGLE;
    if (s_cmd_queue) {
        // gửi non-blocking, nếu đầy thì bỏ qua lệnh này
        xQueueSend(s_cmd_queue, &cmd, 0);
    }
}

// ====== TASK FADE: xử lý bật/tắt với fade mượt ======
static void fade_task(void *param)
{
    app_cmd_t cmd;
    bool desired_on = g_output_state;

    for (;;) {
        // Chờ lệnh (khởi đầu rảnh rỗi)
        if (xQueueReceive(s_cmd_queue, &cmd, portMAX_DELAY) == pdTRUE) {
            if (cmd == CMD_TOGGLE) {
                desired_on = !g_output_state;

                if (desired_on) {
                    // BẬT: đảm bảo công tắc on trước, rồi tăng sáng dần
                    light_driver_set_switch(true);
                    int target = BRIGHTNESS_MAX;

                    while (g_brightness < target) {
                        // Nếu có lệnh mới (nhấn thêm), ngắt vòng fade ngay
                        app_cmd_t new_cmd;
                        if (xQueueReceive(s_cmd_queue, &new_cmd, 0) == pdTRUE) {
                            // đẩy lại lệnh vừa nhận để xử lý ở vòng ngoài
                            xQueueSendToFront(s_cmd_queue, &new_cmd, 0);
                            break;
                        }

                        g_brightness += FADE_STEP_PERCENT;
                        if (g_brightness > target) g_brightness = target;
                        light_driver_set_value(g_brightness);
                        vTaskDelay(pdMS_TO_TICKS(FADE_DELAY_MS));
                    }
                    // Chốt trạng thái nếu không bị ngắt
                    if (g_brightness >= BRIGHTNESS_MAX) {
                        g_output_state = true;
                        ESP_LOGI(TAG, "Light ON (fade done)");
                    }
                } else {
                    // TẮT: giảm sáng dần, rồi tắt công tắc
                    int target = BRIGHTNESS_MIN;

                    while (g_brightness > target) {
                        app_cmd_t new_cmd;
                        if (xQueueReceive(s_cmd_queue, &new_cmd, 0) == pdTRUE) {
                            xQueueSendToFront(s_cmd_queue, &new_cmd, 0);
                            break;
                        }

                        g_brightness -= FADE_STEP_PERCENT;
                        if (g_brightness < target) g_brightness = target;
                        light_driver_set_value(g_brightness);
                        vTaskDelay(pdMS_TO_TICKS(FADE_DELAY_MS));
                    }
                    if (g_brightness <= BRIGHTNESS_MIN) {
                        light_driver_set_switch(false);
                        g_output_state = false;
                        ESP_LOGI(TAG, "Light OFF (fade done)");
                    }
                }
            }
        }
    }
}

// ====== API init / state ======
void app_driver_init(void)
{
    // 1) Khởi tạo nút (nhấn ngắn = toggle)
    button_config_t btn_cfg = {
        .type = BUTTON_TYPE_GPIO,
        .gpio_button_config = {
            .gpio_num     = LIGHT_BUTTON_GPIO,
            .active_level = LIGHT_BUTTON_ACTIVE_LEVEL,
        },
    };
    button_handle_t btn_handle = iot_button_create(&btn_cfg);
    if (btn_handle) {
        iot_button_register_cb(btn_handle, BUTTON_SINGLE_CLICK, push_btn_cb);
        // Không dùng giữ/nhấn lặp nữa
    }

    // 2) Khởi tạo LED driver
    light_driver_config_t driver_config = {
        .gpio_red        = LIGHT_GPIO_RED,
        .gpio_green      = LIGHT_GPIO_GREEN,
        .gpio_blue       = LIGHT_GPIO_BLUE,
        .gpio_cold       = LIGHT_GPIO_COLD,
        .gpio_warm       = LIGHT_GPIO_WARM,
        .fade_period_ms  = LIGHT_FADE_PERIOD_MS, // vẫn giữ để driver nội bộ có thể dùng
        .blink_period_ms = LIGHT_BLINK_PERIOD_MS,
        .freq_hz         = LIGHT_FREQ_HZ,
        .clk_cfg         = LEDC_USE_APB_CLK,
        .duty_resolution = LEDC_TIMER_11_BIT,
    };
    ESP_ERROR_CHECK(light_driver_init(&driver_config));

    // Mặc định TẮT
    light_driver_set_switch(false);
    light_driver_set_value(0);
    g_output_state = false;
    g_brightness   = 0;

    // 3) Tạo queue + task fade
    s_cmd_queue = xQueueCreate(4, sizeof(app_cmd_t));
    configASSERT(s_cmd_queue != NULL);
    xTaskCreate(fade_task, "fade_task", 3072, NULL, 5, NULL);

    ESP_LOGI(TAG, "Init done. Click button to toggle with fade.");
}

// Giữ API này nếu nơi khác còn gọi
int app_driver_set_state(bool state)
{
    // Chuyển về dạng gửi TOGGLE nếu khác trạng thái hiện tại
    if (state != g_output_state && s_cmd_queue) {
        const app_cmd_t cmd = CMD_TOGGLE;
        xQueueSend(s_cmd_queue, &cmd, 0);
    }
    return ESP_OK;
}

bool app_driver_get_state(void)
{
    return g_output_state;
}
