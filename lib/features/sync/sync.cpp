#include "sync.h"
#include "wifi_manager/wifi_manager.h"
#include "device_id/device_id.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// #define API_BASE_URL "http://10.154.107.100:3000/api"
#define API_BASE_URL "https://rfid-attendance-system-gamma.vercel.app/api"
#define SYNC_BATCH_SIZE 10

static bool initialized = false;
static uint32_t last_sync_time = 0;

void sync_init(void) {
    initialized = true;
}

void sync_process(void) {
    if (!wifi_manager_is_connected()) {
        return;
    }
    
    // TODO: Implement batch sync of pending records
    // Read unsynced records from CSV and send to server
}

bool sync_send_attendance(const char* card_id, const char* date, const char* time) {
    if (!wifi_manager_is_connected()) {
        return false;
    }
    
    HTTPClient http;
    http.setTimeout(10000);
    
    char url[128];
    snprintf(url, sizeof(url), "%s/save-attendance", API_BASE_URL);
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    
    StaticJsonDocument<256> doc;
    char device_id[32];
    strncpy(device_id, device_id_get(), sizeof(device_id) - 1);
    doc["device_id"] = device_id;  // Get from device_id_get()
    doc["card_id"] = card_id;
    doc["date"] = date;
    doc["time"] = time;
    
    char json_buffer[256];
    serializeJson(doc, json_buffer);

    // Serial.println("Sending attendance");
    
    int http_code = http.POST(json_buffer);
    http.end();
    
    return (http_code == 200 || http_code == 201);
}

bool sync_register_card(const char* card_id, const char* device_id) {
    if (!wifi_manager_is_connected()) {
        return false;
    }
    
    HTTPClient http;
    http.setTimeout(10000);
    
    char url[128];
    snprintf(url, sizeof(url), "%s/register", API_BASE_URL);
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    
    StaticJsonDocument<256> doc;
    doc["device_id"] = device_id;
    doc["card_id"] = card_id;
    
    char json_buffer[256];
    serializeJson(doc, json_buffer);
    
    int http_code = http.POST(json_buffer);
    http.end();
    
    return (http_code == 200 || http_code == 201);
}

int sync_check_card(const char* card_id, const char* device_id) {
    if (!wifi_manager_is_connected()) {
        return -1;
    }

    HTTPClient http;
    http.setTimeout(10000);

    char url[160];
    snprintf(url, sizeof(url), "%s/check-id?card_id=%s&device_id=%s", API_BASE_URL, card_id, device_id);
    http.begin(url);

    const int http_code = http.GET();
    http.end();

    return (http_code == 200 || http_code == 201) ? 1 : 0;
}
