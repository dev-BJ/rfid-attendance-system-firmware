#include "wifi_manager.h"
#include "nvs_manager/nvs_manager.h"
#include <WiFi.h>
#include <Arduino.h>

#define WIFI_TIMEOUT_MS 30000
#define WIFI_RECONNECT_INTERVAL_MS 10000

static bool initialized = false;
static bool connected = false;
static unsigned long last_reconnect_attempt = 0;
static char ip_address[16] = "0.0.0.0";
static char current_ssid[64] = {0};
static char current_password[64] = {0};

void wifi_manager_init(void) {
    WiFi.mode(WIFI_STA);

    Serial.println("Initializing WiFi...");
    
    // Try to connect with stored credentials
    char ssid[64] = {0};
    char password[64] = {0};
    size_t ssid_len = sizeof(ssid);
    size_t pass_len = sizeof(password);
    
    if (nvs_get_string(KEY_WIFI_SSID, ssid, &ssid_len) == ESP_OK &&
        nvs_get_string(KEY_WIFI_PASS, password, &pass_len) == ESP_OK) {

        Serial.printf("Attempting to reconnect to WiFi: %s\n", ssid);
        wifi_manager_connect(ssid, password);
    }
    
    initialized = true;
}

void wifi_manager_process(void) {
    if (!initialized) return;
    
    if (WiFi.status() == WL_CONNECTED) {
        if (!connected) {
            connected = true;
            strncpy(ip_address, WiFi.localIP().toString().c_str(), sizeof(ip_address) - 1);
            Serial.printf("WiFi connected, IP: %s\n", ip_address);
        }
    } else {
        if (connected) {
            connected = false;
            Serial.println("WiFi disconnected");
        }
        
        // Attempt reconnection if we have credentials
        if (strlen(current_ssid) > 0) {
            unsigned long now = millis();
            if (now - last_reconnect_attempt > WIFI_RECONNECT_INTERVAL_MS) {
                last_reconnect_attempt = now;
                Serial.printf("Attempting to reconnect to WiFi: %s\n", current_ssid);
                WiFi.begin(current_ssid, current_password);
            }
        }
    }
}

bool wifi_manager_is_connected(void) {
    return connected;
}

bool wifi_manager_connect(const char* ssid, const char* password) {
    if (ssid == NULL || strlen(ssid) == 0) return false;
    
    // Store credentials for reconnection
    strncpy(current_ssid, ssid, sizeof(current_ssid) - 1);
    current_ssid[sizeof(current_ssid) - 1] = '\0';
    if (password) {
        strncpy(current_password, password, sizeof(current_password) - 1);
        current_password[sizeof(current_password) - 1] = '\0';
    } else {
        current_password[0] = '\0';
    }
    
    WiFi.begin(ssid, password);
    
    // Wait for connection with timeout
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
        delay(500);
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        // Save credentials
        nvs_set_string(KEY_WIFI_SSID, ssid);
        nvs_set_string(KEY_WIFI_PASS, password);
        return true;
    }
    
    return false;
}

void wifi_manager_disconnect(void) {
    WiFi.disconnect();
    connected = false;
    current_ssid[0] = '\0';
    current_password[0] = '\0';
}

int wifi_manager_get_rssi(void) {
    if (!connected) return -100;
    return WiFi.RSSI();
}

const char* wifi_manager_get_ip(void) {
    return ip_address;
}