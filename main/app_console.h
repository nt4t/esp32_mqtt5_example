/*
 * SPDX-FileCopyrightText: 2022-2023 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef APP_CONSOLE_H
#define APP_CONSOLE_H

#define LED_PIN0 GPIO_NUM_12
#define LED_PIN1 GPIO_NUM_13

extern bool led0_state;
extern bool led1_state;
extern char s_broker_url[];
extern char s_subscribe_topic[];

esp_err_t wifi_nvs_init(void);
esp_err_t wifi_nvs_save_credentials(const char *ssid, const char *password);
esp_err_t wifi_nvs_get_credentials(char *ssid, uint8_t *password, size_t *password_len);
esp_err_t wifi_nvs_clear_credentials(void);
esp_err_t wifi_nvs_has_credentials(void);

esp_err_t broker_nvs_init(void);
esp_err_t broker_nvs_save_url(const char *url);
esp_err_t broker_nvs_get_url(char *url, size_t *url_len);
esp_err_t broker_nvs_clear_url(void);
esp_err_t broker_nvs_has_url(void);

esp_err_t subscribe_nvs_init(void);
esp_err_t subscribe_nvs_save_topic(const char *topic);
esp_err_t subscribe_nvs_get_topic(char *topic, size_t *topic_len);
esp_err_t subscribe_nvs_clear_topic(void);
esp_err_t subscribe_nvs_has_topic(void);

int cmd_led0(int argc, char **argv);
int cmd_led1(int argc, char **argv);
int cmd_broker(int argc, char **argv);
int cmd_wifi(int argc, char **argv);
int cmd_subscribe(int argc, char **argv);

#endif /* APP_CONSOLE_H */
