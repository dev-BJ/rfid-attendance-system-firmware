#include "device_id.h"
#include "nvs_manager/nvs_manager.h"
#include <Arduino.h>
#include <esp_random.h>

#define DEVICE_ID_LENGTH 8
#define DEVICE_ID_KEY "device_id"

static char device_id[DEVICE_ID_LENGTH + 1];

void device_id_init(void) {
    size_t len = sizeof(device_id);
    esp_err_t ret = nvs_get_string(KEY_DEVICE_ID, device_id, &len);
    
    if (ret != ESP_OK || len == 0 || strlen(device_id) == 0) {
        // Generate new device ID
        device_id_generate();
    }
    
    Serial.printf("Device ID: %s\n", device_id);
}

const char* device_id_get(void) {
    return device_id;
}

void device_id_generate(void) {
    // Generate random alphanumeric ID
    const char charset[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    
    for (int i = 0; i < DEVICE_ID_LENGTH; i++) {
        uint32_t rand_val = esp_random();
        device_id[i] = charset[rand_val % (sizeof(charset) - 1)];
    }
    device_id[DEVICE_ID_LENGTH] = '\0';
    
    // Store in NVS
    nvs_set_string(KEY_DEVICE_ID, device_id);
}