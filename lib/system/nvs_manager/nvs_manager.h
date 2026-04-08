#ifndef NVS_MANAGER_H
#define NVS_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NVS_NAMESPACE "attendance"
#define KEY_DEVICE_ID "device_id"
#define KEY_WIFI_SSID "wifi_ssid"
#define KEY_WIFI_PASS "wifi_pass"

esp_err_t nvs_manager_init(void);
esp_err_t nvs_get_string(const char* key, char* value, size_t* length);
esp_err_t nvs_set_string(const char* key, const char* value);
esp_err_t nvs_get_blob_fn(const char* key, void* value, size_t* length);
esp_err_t nvs_set_blob_fn(const char* key, const void* value, size_t length);
esp_err_t nvs_erase_key_fn(const char* key);
esp_err_t nvs_erase_all_fn(void);

#ifdef __cplusplus
}
#endif

#endif // NVS_MANAGER_H