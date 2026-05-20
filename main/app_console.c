/*
 * SPDX-FileCopyrightText: 2022-2023 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_console.h"
#include "driver/gpio.h"
#include "sdkconfig.h"
#include "app_console.h"

static const char *TAG = "mqtt5_example";
#define NVS_WIFI_NAMESPACE "mqtt5_wifi"
#define NVS_WIFI_KEY_SSID "ssid"
#define NVS_WIFI_KEY_PASSWORD "password"
#define NVS_BROKER_NAMESPACE "mqtt5_broker"
#define NVS_BROKER_KEY_URL "url"
#define NVS_SUBSCRIBE_NAMESPACE "mqtt5_subscribe"
#define NVS_SUBSCRIBE_KEY_TOPIC "topic"

static nvs_handle_t s_wifi_nvs_handle;
static nvs_handle_t s_broker_nvs_handle;
static nvs_handle_t s_subscribe_nvs_handle;

esp_err_t mqtt5_wifi_nvs_init(void)
{
    esp_err_t ret = nvs_open(NVS_WIFI_NAMESPACE, NVS_READWRITE, &s_wifi_nvs_handle);
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS namespace %s is corrupted, erasing...", NVS_WIFI_NAMESPACE);
        nvs_erase_all(s_wifi_nvs_handle);
        nvs_commit(s_wifi_nvs_handle);
        ret = nvs_open(NVS_WIFI_NAMESPACE, NVS_READWRITE, &s_wifi_nvs_handle);
    }
    return ret;
}

esp_err_t mqtt5_wifi_nvs_save_credentials(const char *ssid, const char *password)
{
    esp_err_t ret = mqtt5_wifi_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_set_str(s_wifi_nvs_handle, NVS_WIFI_KEY_SSID, ssid);
    if (ret != ESP_OK) {
        return ret;
    }
    if (password && strlen(password) > 0) {
        ret = nvs_set_str(s_wifi_nvs_handle, NVS_WIFI_KEY_PASSWORD, password);
    }
    return nvs_commit(s_wifi_nvs_handle);
}

esp_err_t mqtt5_wifi_nvs_get_credentials(char *ssid, uint8_t *password, size_t *password_len)
{
    esp_err_t ret = mqtt5_wifi_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    size_t ssid_len = 32;
    ret = nvs_get_str(s_wifi_nvs_handle, NVS_WIFI_KEY_SSID, ssid, &ssid_len);
    if (ret != ESP_OK) {
        return ret;
    }
    if (password_len && password) {
        size_t len = 64;
        ret = nvs_get_str(s_wifi_nvs_handle, NVS_WIFI_KEY_PASSWORD, (char *)password, &len);
        if (ret != ESP_OK) {
            memset(password, 0, 64);
            *password_len = 0;
        } else {
            *password_len = len;
        }
    }
    return ret;
}

esp_err_t mqtt5_wifi_nvs_save_password(const char *password)
{
    esp_err_t ret = mqtt5_wifi_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    if (password && strlen(password) > 0) {
        ret = nvs_set_str(s_wifi_nvs_handle, NVS_WIFI_KEY_PASSWORD, password);
    }
    return nvs_commit(s_wifi_nvs_handle);
}

esp_err_t mqtt5_wifi_nvs_clear_credentials(void)
{
    esp_err_t ret = mqtt5_wifi_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    nvs_erase_key(s_wifi_nvs_handle, NVS_WIFI_KEY_SSID);
    nvs_erase_key(s_wifi_nvs_handle, NVS_WIFI_KEY_PASSWORD);
    return nvs_commit(s_wifi_nvs_handle);
}

esp_err_t mqtt5_wifi_nvs_has_credentials(void)
{
    esp_err_t ret = mqtt5_wifi_nvs_init();
    if (ret != ESP_OK) {
        return false;
    }
    nvs_type_t type;
    return nvs_find_key(s_wifi_nvs_handle, NVS_WIFI_KEY_SSID, &type) == ESP_OK;
}

esp_err_t mqtt5_broker_nvs_init(void)
{
    esp_err_t ret = nvs_open(NVS_BROKER_NAMESPACE, NVS_READWRITE, &s_broker_nvs_handle);
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS namespace %s is corrupted, erasing...", NVS_BROKER_NAMESPACE);
        nvs_erase_all(s_broker_nvs_handle);
        nvs_commit(s_broker_nvs_handle);
        ret = nvs_open(NVS_BROKER_NAMESPACE, NVS_READWRITE, &s_broker_nvs_handle);
    }
    return ret;
}

esp_err_t mqtt5_broker_nvs_save_url(const char *url)
{
    esp_err_t ret = mqtt5_broker_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_set_str(s_broker_nvs_handle, NVS_BROKER_KEY_URL, url);
    if (ret != ESP_OK) {
        return ret;
    }
    return nvs_commit(s_broker_nvs_handle);
}

esp_err_t mqtt5_broker_nvs_get_url(char *url, size_t *url_len)
{
    esp_err_t ret = mqtt5_broker_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_get_str(s_broker_nvs_handle, NVS_BROKER_KEY_URL, url, url_len);
    return ret;
}

esp_err_t mqtt5_broker_nvs_clear_url(void)
{
    esp_err_t ret = mqtt5_broker_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    nvs_erase_key(s_broker_nvs_handle, NVS_BROKER_KEY_URL);
    return nvs_commit(s_broker_nvs_handle);
}

esp_err_t mqtt5_broker_nvs_has_url(void)
{
    esp_err_t ret = mqtt5_broker_nvs_init();
    if (ret != ESP_OK) {
        return false;
    }
    nvs_type_t type;
    return nvs_find_key(s_broker_nvs_handle, NVS_BROKER_KEY_URL, &type) == ESP_OK;
}

esp_err_t mqtt5_subscribe_nvs_init(void)
{
    esp_err_t ret = nvs_open(NVS_SUBSCRIBE_NAMESPACE, NVS_READWRITE, &s_subscribe_nvs_handle);
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS namespace %s is corrupted, erasing...", NVS_SUBSCRIBE_NAMESPACE);
        nvs_erase_all(s_subscribe_nvs_handle);
        nvs_commit(s_subscribe_nvs_handle);
        ret = nvs_open(NVS_SUBSCRIBE_NAMESPACE, NVS_READWRITE, &s_subscribe_nvs_handle);
    }
    return ret;
}

esp_err_t mqtt5_subscribe_nvs_save_topic(const char *topic)
{
    esp_err_t ret = mqtt5_subscribe_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_set_str(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC, topic);
    if (ret != ESP_OK) {
        return ret;
    }
    return nvs_commit(s_subscribe_nvs_handle);
}

esp_err_t mqtt5_subscribe_nvs_get_topic(char *topic, size_t *topic_len)
{
    esp_err_t ret = mqtt5_subscribe_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_get_str(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC, topic, topic_len);
    return ret;
}

esp_err_t mqtt5_subscribe_nvs_clear_topic(void)
{
    esp_err_t ret = mqtt5_subscribe_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    nvs_erase_key(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC);
    return nvs_commit(s_subscribe_nvs_handle);
}

esp_err_t mqtt5_subscribe_nvs_has_topic(void)
{
    esp_err_t ret = mqtt5_subscribe_nvs_init();
    if (ret != ESP_OK) {
        return false;
    }
    nvs_type_t type;
    return nvs_find_key(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC, &type) == ESP_OK;
}

esp_err_t mqtt5_get_device_unique_id(char *unique_id, size_t unique_id_len)
{
    if (!unique_id || unique_id_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    uint8_t mac[6];
    esp_err_t ret = esp_wifi_get_mac(WIFI_MODE_STA, mac);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read MAC address");
        return ret;
    }
    snprintf(unique_id, unique_id_len, "rctdev%02x%02x%02x",
             mac[3], mac[4], mac[5]);
    return ESP_OK;
}

int cmd_led0(int argc, char **argv)
{
    if (argc < 2) {
        printf("Usage: led0 <on|off|toggle>\n");
        return ESP_ERR_INVALID_ARG;
    }
    if (strcmp(argv[1], "on") == 0) {
        gpio_set_level(LED_PIN0, 1);
        led0_state = true;
        printf("LED0 on\n");
    } else if (strcmp(argv[1], "off") == 0) {
        gpio_set_level(LED_PIN0, 0);
        led0_state = false;
        printf("LED0 off\n");
    } else if (strcmp(argv[1], "toggle") == 0) {
        led0_state = !led0_state;
        gpio_set_level(LED_PIN0, led0_state);
        printf("LED0 %s\n", led0_state ? "on" : "off");
    } else {
        printf("Unknown led0 subcommand: %s\n", argv[1]);
        printf("Usage: led0 <on|off|toggle>\n");
        return ESP_ERR_INVALID_ARG;
    }
    return ESP_OK;
}

int cmd_led1(int argc, char **argv)
{
    if (argc < 2) {
        printf("Usage: led1 <on|off|toggle>\n");
        return ESP_ERR_INVALID_ARG;
    }
    if (strcmp(argv[1], "on") == 0) {
        gpio_set_level(LED_PIN1, 1);
        led1_state = true;
        printf("LED1 on\n");
    } else if (strcmp(argv[1], "off") == 0) {
        gpio_set_level(LED_PIN1, 0);
        led1_state = false;
        printf("LED1 off\n");
    } else if (strcmp(argv[1], "toggle") == 0) {
        led1_state = !led1_state;
        gpio_set_level(LED_PIN1, led1_state);
        printf("LED1 %s\n", led1_state ? "on" : "off");
    } else {
        printf("Unknown led1 subcommand: %s\n", argv[1]);
        printf("Usage: led1 <on|off|toggle>\n");
        return ESP_ERR_INVALID_ARG;
    }
    return ESP_OK;
}

int cmd_broker(int argc, char **argv)
{
    if (argc < 2) {
        printf("Usage:\n");
        printf("  broker set <url>  - Set MQTT broker URL\n");
        printf("  broker show       - Show stored broker URL\n");
        printf("  broker clear      - Clear stored broker URL\n");
        return ESP_ERR_INVALID_ARG;
    }

    if (strcmp(argv[1], "set") == 0) {
        if (argc < 3) {
            printf("Usage: broker set <url>\n");
            return ESP_ERR_INVALID_ARG;
        }
        const char *url = argv[2];
        esp_err_t ret = mqtt5_broker_nvs_save_url(url);
        if (ret != ESP_OK) {
            printf("Failed to save broker URL\n");
            return ret;
        }
        strncpy(s_broker_url, url, sizeof(s_broker_url));
        printf("Broker URL saved: %s\n", url);
        return ESP_OK;
    } else if (strcmp(argv[1], "show") == 0) {
        char url[128] = {0};
        size_t url_len = sizeof(url);
        esp_err_t ret = mqtt5_broker_nvs_get_url(url, &url_len);
        if (ret != ESP_OK) {
            printf("No broker URL stored\n");
            return ret;
        }
        printf("Stored broker URL: %s\n", url);
        return ESP_OK;
    } else if (strcmp(argv[1], "clear") == 0) {
        esp_err_t ret = mqtt5_broker_nvs_clear_url();
        if (ret != ESP_OK) {
            printf("Failed to clear broker URL\n");
            return ret;
        }
        printf("Broker URL cleared\n");
        return ESP_OK;
    } else {
        printf("Unknown broker subcommand: %s\n", argv[1]);
        printf("Usage:\n");
        printf("  broker set <url>  - Set MQTT broker URL\n");
        printf("  broker show       - Show stored broker URL\n");
        printf("  broker clear      - Clear stored broker URL\n");
        return ESP_ERR_INVALID_ARG;
    }
}

int cmd_wifi(int argc, char **argv)
{
    if (argc < 2) {
        printf("Usage:\n");
        printf("  wifi set <ssid> [password]  - Set WiFi credentials\n");
        printf("  wifi show                   - Show stored WiFi credentials\n");
        printf("  wifi clear                  - Clear stored WiFi credentials\n");
        return ESP_ERR_INVALID_ARG;
    }

    if (strcmp(argv[1], "set") == 0) {
        if (argc < 3) {
            printf("Usage: wifi set <ssid> [password]\n");
            return ESP_ERR_INVALID_ARG;
        }
        const char *ssid = argv[2];
        const char *password = (argc > 3) ? argv[3] : "";
        esp_err_t ret = mqtt5_wifi_nvs_save_credentials(ssid, password);
        if (ret != ESP_OK) {
            printf("Failed to save credentials\n");
            return ret;
        }
        printf("WiFi credentials saved (ssid: %s)\n", ssid);
        return ESP_OK;
    } else if (strcmp(argv[1], "password") == 0) {
        if (argc < 3) {
            printf("Usage: wifi password <password>\n");
            return ESP_ERR_INVALID_ARG;
        }
        const char *password = argv[2];
        esp_err_t ret = mqtt5_wifi_nvs_save_password(password);
        if (ret != ESP_OK) {
            printf("Failed to save password\n");
            return ret;
        }
        printf("WiFi password saved\n");
        return ESP_OK;
    } else if (strcmp(argv[1], "show") == 0) {
        char ssid[33] = {0};
        uint8_t password[64] = {0};
        size_t password_len = 0;
        esp_err_t ret = mqtt5_wifi_nvs_get_credentials(ssid, password, &password_len);
        if (ret != ESP_OK) {
            printf("No WiFi credentials stored\n");
            return ret;
        }
        printf("Stored WiFi credentials:\n");
        printf("  SSID: %s\n", ssid);
        if (password_len > 0) {
            printf("  Password: %.*s\n", password_len, password);
        } else {
            printf("  Password: (empty)\n");
        }
        return ESP_OK;
    } else if (strcmp(argv[1], "clear") == 0) {
        esp_err_t ret = mqtt5_wifi_nvs_clear_credentials();
        if (ret != ESP_OK) {
            printf("Failed to clear credentials\n");
            return ret;
        }
        printf("WiFi credentials cleared\n");
        return ESP_OK;
    } else {
        printf("Unknown wifi subcommand: %s\n", argv[1]);
        printf("Usage:\n");
        printf("  wifi set <ssid> [password]  - Set WiFi credentials\n");
        printf("  wifi password <password>    - Set WiFi password only\n");
        printf("  wifi show                   - Show stored WiFi credentials\n");
        printf("  wifi clear                  - Clear stored WiFi credentials\n");
        return ESP_ERR_INVALID_ARG;
    }
}

int cmd_subscribe(int argc, char **argv)
{
    if (argc < 2) {
        printf("Usage:\n");
        printf("  subscribe set <topic>  - Set MQTT subscribe topic\n");
        printf("  subscribe show         - Show stored subscribe topic\n");
        printf("  subscribe clear        - Clear stored subscribe topic\n");
        return ESP_ERR_INVALID_ARG;
    }

    if (strcmp(argv[1], "set") == 0) {
        if (argc < 3) {
            printf("Usage: subscribe set <topic>\n");
            return ESP_ERR_INVALID_ARG;
        }
        const char *topic = argv[2];
        esp_err_t ret = mqtt5_subscribe_nvs_save_topic(topic);
        if (ret != ESP_OK) {
            printf("Failed to save subscribe topic\n");
            return ret;
        }
        strncpy(s_subscribe_topic, topic, sizeof(s_subscribe_topic));
        printf("Subscribe topic saved: %s\n", topic);
        return ESP_OK;
    } else if (strcmp(argv[1], "show") == 0) {
        char topic[128] = {0};
        size_t topic_len = sizeof(topic);
        esp_err_t ret = mqtt5_subscribe_nvs_get_topic(topic, &topic_len);
        if (ret != ESP_OK) {
            printf("No subscribe topic stored\n");
            return ret;
        }
        printf("Stored subscribe topic: %s\n", topic);
        return ESP_OK;
    } else if (strcmp(argv[1], "clear") == 0) {
        esp_err_t ret = mqtt5_subscribe_nvs_clear_topic();
        if (ret != ESP_OK) {
            printf("Failed to clear subscribe topic\n");
            return ret;
        }
        printf("Subscribe topic cleared\n");
        return ESP_OK;
    } else {
        printf("Unknown subscribe subcommand: %s\n", argv[1]);
        printf("Usage:\n");
        printf("  subscribe set <topic>  - Set MQTT subscribe topic\n");
        printf("  subscribe show         - Show stored subscribe topic\n");
        printf("  subscribe clear        - Clear stored subscribe topic\n");
        return ESP_ERR_INVALID_ARG;
    }
}
