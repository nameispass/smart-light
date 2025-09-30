

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "app_storage.h"
#include "app_priv.h"

static const char *TAG = "light_drivers";

void app_main()
{
    int i = 0;

    // Log thông tin thay vì lỗi
    ESP_LOGI(TAG, "app_main");

    /**
     * @brief NVS Flash initialization
     */
    ESP_LOGI(TAG, "NVS Flash initialization");
    esp_err_t ret = app_storage_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS initialization failed: %s", esp_err_to_name(ret));
        return;  // Dừng thực thi nếu có lỗi
    }

    /**
     * @brief Application driver initialization
     */
    ESP_LOGI(TAG, "Application driver initialization");
    app_driver_init();  // Không cần lưu kết quả trả về vì hàm này có kiểu void

    while (1) {
        ESP_LOGI(TAG, "[%02d] Hello world!", i++);
        vTaskDelay(pdMS_TO_TICKS(5000));  // Đảm bảo vòng lặp không bị treo
    }
}
