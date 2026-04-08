#include "nvs_manager.h"
#include <nvs.h>
#include <nvs_flash.h>

static nvs_handle_t my_nvs_handle;
static bool initialized = false;

esp_err_t nvs_manager_init(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    
    if (ret != ESP_OK) {
        return ret;
    }
    
    ret = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &my_nvs_handle);
    if (ret != ESP_OK) {
        return ret;
    }
    
    initialized = true;
    return ESP_OK;
}

esp_err_t nvs_get_string(const char* key, char* value, size_t* length) {
    if (!initialized) return ESP_FAIL;
    return nvs_get_str(my_nvs_handle, key, value, length);
}

esp_err_t nvs_set_string(const char* key, const char* value) {
    if (!initialized) return ESP_FAIL;
    esp_err_t ret = nvs_set_str(my_nvs_handle, key, value);
    if (ret == ESP_OK) {
        nvs_commit(my_nvs_handle);
    }
    return ret;
}

esp_err_t nvs_get_blob_fn(const char* key, void* value, size_t* length) {
    if (!initialized) return ESP_FAIL;
    return nvs_get_blob(my_nvs_handle, key, value, length);
}

esp_err_t nvs_set_blob_fn(const char* key, const void* value, size_t length) {
    if (!initialized) return ESP_FAIL;
    esp_err_t ret = nvs_set_blob(my_nvs_handle, key, value, length);
    if (ret == ESP_OK) {
        nvs_commit(my_nvs_handle);
    }
    return ret;
}

esp_err_t nvs_erase_key_fn(const char* key) {
    if (!initialized) return ESP_FAIL;
    return nvs_erase_key(my_nvs_handle, key);
}

esp_err_t nvs_erase_all_fn(void) {
    if (!initialized) return ESP_FAIL;
    return nvs_erase_all(my_nvs_handle);
}