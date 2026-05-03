idf_component_register(SRCS "app_main.c"
                    PRIV_REQUIRES mqtt nvs_flash esp_netif console esp_driver_usb_serial_jtag
                    INCLUDE_DIRS ".")
