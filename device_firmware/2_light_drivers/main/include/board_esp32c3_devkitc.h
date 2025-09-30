// Copyright 2020 Espressif Systems (Shanghai) Co. Ltd.

// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at

//     http://www.apache.org/licenses/LICENSE-2.0

// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef __BOARD_ESP32C3_DEVKITC_H__
#define __BOARD_ESP32C3_DEVKITC_H__

#define LIGHT_BUTTON_GPIO          9    /* This is the button that is used for toggling the output */
#define LIGHT_BUTTON_ACTIVE_LEVEL  0

/**
 * @brief Light driver Macro
 */
#define LIGHT_GPIO_RED          3
#define LIGHT_GPIO_GREEN        4
#define LIGHT_GPIO_BLUE         5
#define LIGHT_GPIO_COLD         7
#define LIGHT_GPIO_WARM         10
#define LIGHT_FADE_PERIOD_MS    100     /**< The time from the current state to the next state */
#define LIGHT_BLINK_PERIOD_MS   1500    /**< Period of blinking lights */
#define LIGHT_FREQ_HZ           5000    /**< frequency of ledc signal */

#endif /**< __BOARD_ESP32C3_DEVKITC_H__ */

// #pragma once
// #include "driver/gpio.h"

// /* ========== LED channels (PWM/LEDC) ========== */
// /* Ví dụ đấu 3 LED rời: R/G/B qua điện trở ~220Ω xuống GND.
//    Nếu bạn dùng board khác có LED on-board, chỉnh lại GPIO tương ứng. */
// #define LIGHT_GPIO_RED            GPIO_NUM_8
// #define LIGHT_GPIO_GREEN          GPIO_NUM_6
// #define LIGHT_GPIO_BLUE           GPIO_NUM_7

// /* Không dùng trên DevKitC3 demo (chỉ RGB) */
// #define LIGHT_GPIO_COLD           ((gpio_num_t)-1)
// #define LIGHT_GPIO_WARM           ((gpio_num_t)-1)

// /* ========== Button ========== */
// /* Dùng nút BOOT của C3: thường là GPIO9, active-low (nhấn = mức 0) */
// #define LIGHT_BUTTON_GPIO         GPIO_NUM_9
// #define LIGHT_BUTTON_ACTIVE_LEVEL 0  /* 0 = active-low, 1 = active-high */

// /* ========== LEDC PWM & hiệu ứng ========== */
// #define LIGHT_FREQ_HZ             1000     /* 1 kHz là mượt; có thể tăng 2–5 kHz nếu muốn */
// #define LIGHT_FADE_PERIOD_MS      300      /* thời gian fade mặc định */
// #define LIGHT_BLINK_PERIOD_MS     600      /* chu kỳ blink/breath mặc định */

