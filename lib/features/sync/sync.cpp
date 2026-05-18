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
    
    return (http_code == 200 || http_code == 201 || http_code == 409);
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

std::tuple<int, std::string, std::string, std::string> sync_check_card(const char* card_id, const char* device_id) {
    // If not connected, return status -1 and an empty string (or error message)
    if (!wifi_manager_is_connected()) {
        return {-1, "", "", ""}; 
    }

    HTTPClient http;
    http.setTimeout(10000);

    char url[160];
    snprintf(url, sizeof(url), "%s/student-cards/card?card_id=%s&device_id=%s", API_BASE_URL, card_id, device_id);
    http.begin(url);

    const int http_code = http.GET();
    std::string response_payload = "";

    // If HTTP request succeeds, capture the server's string response
    if (http_code > 0) {
        response_payload = http.getString().c_str(); 
    }

    Serial.print("HTTP Response: ");
    Serial.println(response_payload.c_str());

    StaticJsonDocument<256> doc;

    DeserializationError error = deserializeJson(doc, response_payload);

    // 4. Test for parsing success
    if (error) {
        Serial.print("JSON Parsing failed: ");
        Serial.println(error.f_str());
        return {-1, "", "", ""};
    }
    
    http.end();

    // Map your success/failure codes and bundle with the server payload
    int status = (http_code == 200 || http_code == 201) ? 1 : 0;
    
    return {status, doc["parent_phone"], doc["matric_no"], doc["course_code"]};
}


int sync_verify_card(const char* card_id, const char* device_id) {
    if (!wifi_manager_is_connected()) {
        return -1;
    }

    HTTPClient http;
    http.setTimeout(10000);

    char url[160];
    snprintf(url, sizeof(url), "%s/student-cards/card", API_BASE_URL, card_id, device_id);
    http.begin(url);

    StaticJsonDocument<256> doc;
    doc["device_id"] = device_id;
    doc["card_id"] = card_id;
    
    char json_buffer[256];
    serializeJson(doc, json_buffer);

    const int http_code = http.PUT(json_buffer);
    http.end();

    return (http_code == 200 || http_code == 201) ? 1 : 0;
}

void sync_send_sms(const std::string& number, const std::string& message) {
  Serial2.println("AT+CMGF=1"); // Set SMS to text mode
  delay(500);
  
  Serial2.print("AT+CMGS=\"");
  Serial2.print(number.c_str());
  Serial2.println("\"");
  delay(500);
  
  Serial.println(message.c_str());
  Serial2.print(message.c_str()); // Message payload
  delay(500);
  
  Serial2.write(26); // ASCII code for Ctrl+Z to execute send
  delay(5000); 
  
  Serial.println("Command sequence sent. Check Serial Monitor for modem response.");
}