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
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "protocol_examples_common.h"
#include "example_common_private.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_console.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

static const char *TAG = "mqtt5_example";
#define PROMPT_STR CONFIG_IDF_TARGET
#define NVS_WIFI_NAMESPACE "mqtt5_wifi"
#define NVS_WIFI_KEY_SSID "ssid"
#define NVS_WIFI_KEY_PASSWORD "password"
#define NVS_BROKER_NAMESPACE "mqtt5_broker"
#define NVS_BROKER_KEY_URL "url"
#define NVS_SUBSCRIBE_NAMESPACE "mqtt5_subscribe"
#define NVS_SUBSCRIBE_KEY_TOPIC "topic"
#define LED_PIN0 GPIO_NUM_12
#define LED_PIN1 GPIO_NUM_13
static bool led0_state = false;
static bool led1_state = false;
static char s_broker_url[128] = CONFIG_BROKER_URL;
static nvs_handle_t s_broker_nvs_handle;
static char s_ip_addr[64] = "0.0.0.0";
static char s_subscribe_topic[128] = "/topic/qos0";
static nvs_handle_t s_subscribe_nvs_handle;

#if SOC_USB_SERIAL_JTAG_SUPPORTED
#if !CONFIG_ESP_CONSOLE_SECONDARY_NONE
#warning "A secondary serial console is not useful when using the console component. Please disable it in menuconfig."
#endif
#endif

static nvs_handle_t s_wifi_nvs_handle;
static bool s_wifi_connected = false;
static esp_mqtt_client_handle_t s_mqtt_client = NULL;

static int cmd_led0(int argc, char **argv)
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

static int cmd_led1(int argc, char **argv)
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

static esp_err_t wifi_nvs_init(void)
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

static esp_err_t wifi_nvs_save_credentials(const char *ssid, const char *password)
{
    esp_err_t ret = wifi_nvs_init();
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

static esp_err_t wifi_nvs_get_credentials(char *ssid, uint8_t *password, size_t *password_len)
{
    esp_err_t ret = wifi_nvs_init();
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

static esp_err_t wifi_nvs_clear_credentials(void)
{
    esp_err_t ret = wifi_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    nvs_erase_key(s_wifi_nvs_handle, NVS_WIFI_KEY_SSID);
    nvs_erase_key(s_wifi_nvs_handle, NVS_WIFI_KEY_PASSWORD);
    return nvs_commit(s_wifi_nvs_handle);
}

static esp_err_t wifi_nvs_has_credentials(void)
{
    esp_err_t ret = wifi_nvs_init();
    if (ret != ESP_OK) {
        return false;
    }
    nvs_type_t type;
    return nvs_find_key(s_wifi_nvs_handle, NVS_WIFI_KEY_SSID, &type) == ESP_OK;
}

static esp_err_t broker_nvs_init(void)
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

static esp_err_t broker_nvs_save_url(const char *url)
{
    esp_err_t ret = broker_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_set_str(s_broker_nvs_handle, NVS_BROKER_KEY_URL, url);
    if (ret != ESP_OK) {
        return ret;
    }
    return nvs_commit(s_broker_nvs_handle);
}

static esp_err_t broker_nvs_get_url(char *url, size_t *url_len)
{
    esp_err_t ret = broker_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_get_str(s_broker_nvs_handle, NVS_BROKER_KEY_URL, url, url_len);
    return ret;
}

static esp_err_t broker_nvs_clear_url(void)
{
    esp_err_t ret = broker_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    nvs_erase_key(s_broker_nvs_handle, NVS_BROKER_KEY_URL);
    return nvs_commit(s_broker_nvs_handle);
}

static esp_err_t broker_nvs_has_url(void)
{
    esp_err_t ret = broker_nvs_init();
    if (ret != ESP_OK) {
        return false;
    }
    nvs_type_t type;
    return nvs_find_key(s_broker_nvs_handle, NVS_BROKER_KEY_URL, &type) == ESP_OK;
}

static esp_err_t subscribe_nvs_init(void)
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

static esp_err_t subscribe_nvs_save_topic(const char *topic)
{
    esp_err_t ret = subscribe_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_set_str(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC, topic);
    if (ret != ESP_OK) {
        return ret;
    }
    return nvs_commit(s_subscribe_nvs_handle);
}

static esp_err_t subscribe_nvs_get_topic(char *topic, size_t *topic_len)
{
    esp_err_t ret = subscribe_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    ret = nvs_get_str(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC, topic, topic_len);
    return ret;
}

static esp_err_t subscribe_nvs_clear_topic(void)
{
    esp_err_t ret = subscribe_nvs_init();
    if (ret != ESP_OK) {
        return ret;
    }
    nvs_erase_key(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC);
    return nvs_commit(s_subscribe_nvs_handle);
}

static esp_err_t subscribe_nvs_has_topic(void)
{
    esp_err_t ret = subscribe_nvs_init();
    if (ret != ESP_OK) {
        return false;
    }
    nvs_type_t type;
    return nvs_find_key(s_subscribe_nvs_handle, NVS_SUBSCRIBE_KEY_TOPIC, &type) == ESP_OK;
}

static int cmd_broker(int argc, char **argv)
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
        esp_err_t ret = broker_nvs_save_url(url);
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
        esp_err_t ret = broker_nvs_get_url(url, &url_len);
        if (ret != ESP_OK) {
            printf("No broker URL stored\n");
            return ret;
        }
        printf("Stored broker URL: %s\n", url);
        return ESP_OK;
    } else if (strcmp(argv[1], "clear") == 0) {
        esp_err_t ret = broker_nvs_clear_url();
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

static int cmd_wifi(int argc, char **argv)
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
        esp_err_t ret = wifi_nvs_save_credentials(ssid, password);
        if (ret != ESP_OK) {
            printf("Failed to save credentials\n");
            return ret;
        }
        printf("WiFi credentials saved (ssid: %s)\n", ssid);
        return ESP_OK;
    } else if (strcmp(argv[1], "show") == 0) {
        char ssid[33] = {0};
        uint8_t password[64] = {0};
        size_t password_len = 0;
        esp_err_t ret = wifi_nvs_get_credentials(ssid, password, &password_len);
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
        esp_err_t ret = wifi_nvs_clear_credentials();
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
        printf("  wifi show                   - Show stored WiFi credentials\n");
        printf("  wifi clear                  - Clear stored WiFi credentials\n");
        return ESP_ERR_INVALID_ARG;
    }
}

static int cmd_subscribe(int argc, char **argv)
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
        esp_err_t ret = subscribe_nvs_save_topic(topic);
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
        esp_err_t ret = subscribe_nvs_get_topic(topic, &topic_len);
        if (ret != ESP_OK) {
            printf("No subscribe topic stored\n");
            return ret;
        }
        printf("Stored subscribe topic: %s\n", topic);
        return ESP_OK;
    } else if (strcmp(argv[1], "clear") == 0) {
        esp_err_t ret = subscribe_nvs_clear_topic();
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

static void log_error_if_nonzero(const char *message, int error_code)
{
    if (error_code != 0) {
        ESP_LOGE(TAG, "Last error %s: 0x%x", message, error_code);
    }
}

static esp_mqtt5_user_property_item_t user_property_arr[] = {
        {"board", "esp32"},
        {"u", "user"},
        {"p", "password"}
    };

#define USE_PROPERTY_ARR_SIZE   sizeof(user_property_arr)/sizeof(esp_mqtt5_user_property_item_t)

static esp_mqtt5_connection_property_config_t connect_property = {
    .session_expiry_interval = 0,
};

static esp_mqtt_client_config_t mqtt5_cfg = {
    .session.protocol_ver = MQTT_PROTOCOL_V_5,
    .network.disable_auto_reconnect = false,
    .network.reconnect_timeout_ms = 60000,
    .credentials.username = "123",
    .credentials.authentication.password = "456",
};

static esp_mqtt5_publish_property_config_t publish_property = {
    .payload_format_indicator = 0,
    .message_expiry_interval = 0,
};

static esp_mqtt5_subscribe_property_config_t subscribe_property = {
    .subscribe_id = 0,
};

static esp_mqtt5_subscribe_property_config_t subscribe1_property = {
    .subscribe_id = 0,
};

static esp_mqtt5_unsubscribe_property_config_t unsubscribe_property = {
    .is_share_subscribe = false,
    .share_name = NULL,
};

static esp_mqtt5_disconnect_property_config_t disconnect_property = {
    .session_expiry_interval = 0,
};

static void mqtt5_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);

static void print_user_property(mqtt5_user_property_handle_t user_property)
{
    if (user_property) {
        uint8_t count = esp_mqtt5_client_get_user_property_count(user_property);
        if (count) {
            esp_mqtt5_user_property_item_t *item = malloc(count * sizeof(esp_mqtt5_user_property_item_t));
            if (esp_mqtt5_client_get_user_property(user_property, item, &count) == ESP_OK) {
                for (int i = 0; i < count; i ++) {
                    esp_mqtt5_user_property_item_t *t = &item[i];
                    ESP_LOGI(TAG, "key is %s, value is %s", t->key, t->value);
                    free((char *)t->key);
                    free((char *)t->value);
                }
            }
            free(item);
        }
    }
}

/**
 * @brief WiFi event handler
 */
static void wifi_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_netif_ip_info_t *ip = NULL;
    if (base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip = &((ip_event_got_ip_t *)event_data)->ip_info;
        snprintf(s_ip_addr, sizeof(s_ip_addr), "%d.%d.%d.%d",
            (uint8_t)((ip->ip.addr & 0xFF)),
            (uint8_t)((ip->ip.addr >> 8) & 0xFF),
            (uint8_t)((ip->ip.addr >> 16) & 0xFF),
            (uint8_t)((ip->ip.addr >> 24) & 0xFF));
        ESP_LOGI(TAG, "WiFi connected, IP: %s", s_ip_addr);
        gpio_set_level(LED_PIN1, 1);
        led1_state = true;
        vTaskDelay(pdMS_TO_TICKS(3000));
        esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt5_cfg);
        esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt5_event_handler, NULL);
        esp_mqtt_client_start(client);
        s_mqtt_client = client;
        ESP_LOGI(TAG, "MQTT client started");
    } else if (base == WIFI_EVENT && event_id == WIFI_EVENT_STA_CONNECTED) {
        s_wifi_connected = true;
        ESP_LOGI(TAG, "WiFi connected");
    } else if (base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        s_wifi_connected = false;
        ESP_LOGI(TAG, "WiFi disconnected");
        gpio_set_level(LED_PIN1, 0);
        led1_state = false;
        if (s_mqtt_client) {
            esp_mqtt_client_destroy(s_mqtt_client);
            s_mqtt_client = NULL;
        }
        esp_wifi_connect();
        ESP_LOGI(TAG, "Retrying WiFi connection...");
    }
}

/**
 *  This function is called by the MQTT client event loop.
 *
 * @param handler_args user data registered to the event.
 * @param base Event base for the handler(always MQTT Base in this example).
 * @param event_id The id for the received event.
 * @param event_data The data for the event, esp_mqtt_event_handle_t.
 */
static void mqtt5_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32, base, event_id);
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;
    int msg_id;

    ESP_LOGD(TAG, "free heap size is %" PRIu32 ", minimum %" PRIu32, esp_get_free_heap_size(), esp_get_minimum_free_heap_size());
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        msg_id = esp_mqtt_client_publish(client, "/topic/qos1", s_ip_addr, 0, 1, 1);
        ESP_LOGI(TAG, "sent publish successful, msg_id=%d", msg_id);

        msg_id = esp_mqtt_client_subscribe(client, s_subscribe_topic, 0);
        ESP_LOGI(TAG, "sent subscribe successful, msg_id=%d, topic=%s", msg_id, s_subscribe_topic);
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        print_user_property(event->property->user_property);
        break;
    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        msg_id = esp_mqtt_client_publish(client, "/topic/qos0", "data", 0, 0, 0);
        ESP_LOGI(TAG, "sent publish successful, msg_id=%d", msg_id);
        break;
    case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        esp_mqtt_client_disconnect(client);
        break;
    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        ESP_LOGI(TAG, "TOPIC=%.*s", event->topic_len, event->topic);
        ESP_LOGI(TAG, "DATA=%.*s", event->data_len, event->data);
        if (strstr(event->data, "led0_toggle")) {
            printf("LED_0=%.*s\r\n", event->data_len, event->data);
            led0_state = !led0_state;
            gpio_set_level(LED_PIN0, led0_state);
        }
        if (strstr(event->data, "led1_toggle")) {
            printf("LED_1=%.*s\r\n", event->data_len, event->data);
            led1_state = !led1_state;
            gpio_set_level(LED_PIN1, led1_state);
        }
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        ESP_LOGI(TAG, "MQTT5 return code is %d", event->error_handle->connect_return_code);
        if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
            log_error_if_nonzero("reported from esp-tls", event->error_handle->esp_tls_last_esp_err);
            log_error_if_nonzero("reported from tls stack", event->error_handle->esp_tls_stack_err);
            log_error_if_nonzero("captured as transport's socket errno",  event->error_handle->esp_transport_sock_errno);
            ESP_LOGI(TAG, "Last errno string (%s)", strerror(event->error_handle->esp_transport_sock_errno));
        }
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }
}

void app_main(void)
{
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    /* Prompt to be printed before each line.
     * This can be customized, made dynamic, etc.
     */
    repl_config.prompt = PROMPT_STR ">";
    repl_config.max_cmdline_length = CONFIG_CONSOLE_MAX_COMMAND_LINE_LENGTH;

    /* Register commands */
    esp_console_register_help_command();

    ESP_LOGI(TAG, "[APP] Startup..");
    ESP_LOGI(TAG, "[APP] Free memory: %" PRIu32 " bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "[APP] IDF version: %s", esp_get_idf_version());

    esp_log_level_set("*", ESP_LOG_INFO);
    esp_log_level_set("mqtt_client", ESP_LOG_VERBOSE);
    esp_log_level_set("mqtt_example", ESP_LOG_VERBOSE);
    esp_log_level_set("transport_base", ESP_LOG_VERBOSE);
    esp_log_level_set("esp-tls", ESP_LOG_VERBOSE);
    esp_log_level_set("transport", ESP_LOG_VERBOSE);
    esp_log_level_set("outbox", ESP_LOG_VERBOSE);

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    if (broker_nvs_has_url()) {
        char url[128] = {0};
        size_t url_len = sizeof(url);
        if (broker_nvs_get_url(url, &url_len) == ESP_OK) {
            strncpy(s_broker_url, url, sizeof(s_broker_url));
            ESP_LOGI(TAG, "Loaded broker URL from NVS: %s", s_broker_url);
        }
    } else {
        ESP_LOGI(TAG, "No broker URL stored, using default: %s", s_broker_url);
    }
    mqtt5_cfg.broker.address.uri = s_broker_url;

    if (subscribe_nvs_has_topic()) {
        char topic[128] = {0};
        size_t topic_len = sizeof(topic);
        if (subscribe_nvs_get_topic(topic, &topic_len) == ESP_OK) {
            strncpy(s_subscribe_topic, topic, sizeof(s_subscribe_topic));
            ESP_LOGI(TAG, "Loaded subscribe topic from NVS: %s", s_subscribe_topic);
        }
    } else {
        ESP_LOGI(TAG, "No subscribe topic stored, using default: %s", s_subscribe_topic);
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t err = esp_wifi_init(&cfg);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "WiFi init failed");
    }
    esp_netif_inherent_config_t netif_config = ESP_NETIF_INHERENT_DEFAULT_WIFI_STA();
    netif_config.if_desc = EXAMPLE_NETIF_DESC_STA;
    netif_config.route_prio = 128;
    esp_netif_t *sta_netif = esp_netif_create_wifi(WIFI_IF_STA, &netif_config);
    esp_wifi_set_default_wifi_sta_handlers();
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();

    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL);

    if (wifi_nvs_has_credentials()) {
        char ssid[33] = {0};
        uint8_t password[64] = {0};
        size_t password_len = 0;
        if (wifi_nvs_get_credentials(ssid, password, &password_len) == ESP_OK) {
            wifi_config_t wifi_cfg = {
                .sta = {
                    .ssid = {0},
                    .password = {0},
                    .scan_method = WIFI_ALL_CHANNEL_SCAN,
                    .sort_method = WIFI_CONNECT_AP_BY_SIGNAL,
                    .threshold.rssi = -127,
                    .threshold.authmode = WIFI_AUTH_OPEN,
                },
            };
            strncpy((char *)wifi_cfg.sta.ssid, ssid, sizeof(wifi_cfg.sta.ssid));
            if (password_len > 0) {
                strncpy((char *)wifi_cfg.sta.password, (char *)password, sizeof(wifi_cfg.sta.password));
            }
            ESP_LOGI(TAG, "Using stored WiFi credentials (ssid: %s)", ssid);
            esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg);
            esp_wifi_connect();
            vTaskDelay(pdMS_TO_TICKS(3000));
            ESP_LOGI(TAG, "WiFi connect attempted (ssid: %s)", ssid);
        }
    } else {
        ESP_LOGI(TAG, "No stored WiFi credentials");
    }

// #if defined(CONFIG_ESP_CONSOLE_USB_CDC)
//     esp_console_dev_usb_cdc_config_t hw_config = ESP_CONSOLE_DEV_CDC_CONFIG_DEFAULT();
//     ESP_ERROR_CHECK(esp_console_new_repl_usb_cdc(&hw_config, &repl_config, &repl));
// #endif

#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
    esp_console_dev_usb_serial_jtag_config_t hw_config = ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_usb_serial_jtag(&hw_config, &repl_config, &repl));
#endif

    esp_console_cmd_t cmd_wifi_reg = {
        .command = "wifi",
        .help = "WiFi credential management: wifi <set|show|clear> [args]",
        .hint = "<set|show|clear>",
        .func = &cmd_wifi,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_wifi_reg));
    esp_console_cmd_t cmd_broker_reg = {
        .command = "broker",
        .help = "Broker URL management: broker <set|show|clear> [args]",
        .hint = "<set|show|clear>",
        .func = &cmd_broker,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_broker_reg));
    esp_console_cmd_t cmd_subscribe_reg = {
        .command = "subscribe",
        .help = "Subscribe topic management: subscribe <set|show|clear> [args]",
        .hint = "<set|show|clear>",
        .func = &cmd_subscribe,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_subscribe_reg));
    esp_console_cmd_t cmd_led0_reg = {
        .command = "led0",
        .help = "LED0 control: led0 <on|off|toggle>",
        .hint = "<on|off|toggle>",
        .func = &cmd_led0,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_led0_reg));
    esp_console_cmd_t cmd_led1_reg = {
        .command = "led1",
        .help = "LED1 control: led1 <on|off|toggle>",
        .hint = "<on|off|toggle>",
        .func = &cmd_led1,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd_led1_reg));
    gpio_config_t io_conf0 = {
        .pin_bit_mask = (1ULL << LED_PIN0),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf0));
    gpio_set_level(LED_PIN0, 0);
    gpio_config_t io_conf1 = {
        .pin_bit_mask = (1ULL << LED_PIN1),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf1));
    gpio_set_level(LED_PIN0, led0_state);
    gpio_set_level(LED_PIN1, led1_state);
    esp_wifi_connect();
    ESP_ERROR_CHECK(esp_console_start_repl(repl));
}
