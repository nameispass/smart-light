set(srcs
    "app_main.c"
    "app_driver.c"
)

set(include_dirs "include")
set(DEVELOPMENT_BOARD "board_esp32c3_devkitc.h")

idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS ${include_dirs}

    # main trực tiếp include các header này → cần khai báo dependency tại đây
    PRIV_REQUIRES
        nvs_flash        # vì app_main.c include "nvs_flash.h"
        button           # vì app_driver.c include "iot_button.h"
        app_storage      # nếu main/ có include header của app_storage
        light_driver     # nếu main/ có include header của light_driver

    # phụ thuộc “công khai” (đã có cũng được giữ)
    REQUIRES
        esp_local_ctrl

    # nhúng file text (thay cho biến cũ COMPONENT_EMBED_TXTFILES)
    EMBED_TXTFILES
        cacert.pem
        prvtkey.pem
)

# Đặt macro chuỗi cho #include DEVELOPMENT_BOARD
# (local cho component main, tránh làm global toàn project)
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    DEVELOPMENT_BOARD=\"${DEVELOPMENT_BOARD}\"
)
