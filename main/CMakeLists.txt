idf_component_register(SRCS "app_main.c" "app_console.c"
                     PRIV_REQUIRES mqtt nvs_flash esp_netif console esp_driver_usb_serial_jtag esp_wifi
                     INCLUDE_DIRS ".")
