#include "ble_manager.h"
#include "wifi_manager/wifi_manager.h"
#include "nvs_manager/nvs_manager.h"
#include <NimBLEDevice.h>
#include <string.h>
#include <string>

#define DEVICE_NAME "FUNNAB-Attendance"
#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_SSID_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a6"
#define CHAR_PASSWORD_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a7"
#define CHAR_STORE_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_STATUS_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a9"

static NimBLEServer *pServer = NULL;
static bool device_connected = false;
static bool old_device_connected = false;
NimBLECharacteristic *pStatusChar = NULL;

Config config;

class ServerCallbacks : public NimBLEServerCallbacks
{
    void onConnect(NimBLEServer *pServer, NimBLEConnInfo &pInfo) override
    {
        device_connected = true;
        pStatusChar->setValue(0x00);
        Serial.println("BLE client connected");
    }

    void onDisconnect(NimBLEServer *pServer, NimBLEConnInfo &pInfo, int reason) override
    {
        device_connected = false;
        pStatusChar->setValue(0x00);
        Serial.println("BLE client disconnected");
    }
} serverCallbacks;

class CharCallbacks : public NimBLECharacteristicCallbacks
{
    void onWrite(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo &pInfo) override
    {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0)
        {
            if (pCharacteristic->getUUID().equals(BLEUUID(CHAR_SSID_UUID)))
            {
                config.ssid = value;
                Serial.print("New SSID: ");
                Serial.println(config.ssid.c_str());
            }
            else if (pCharacteristic->getUUID().equals(BLEUUID(CHAR_PASSWORD_UUID)))
            {
                config.password = value;
                Serial.print("New Password: ");
                Serial.println(config.password.c_str());
            }
            else if (pCharacteristic->getUUID().equals(BLEUUID(CHAR_STORE_UUID)))
            {
                Serial.println("Store command received");

                if (!config.ssid.empty() && !config.password.empty())
                {

                    Serial.println("Storing credentials");
                    // ble_manager_stop(); // Important
                    // delay(500);

                    wifi_manager_connect(config.ssid.c_str(), config.password.c_str());

                    nvs_set_string(KEY_WIFI_SSID, config.ssid.c_str());
                    nvs_set_string(KEY_WIFI_PASS, config.password.c_str());

                    pStatusChar->setValue(0x01);
                }
            }
        }
    }

} characteristicCallbacks;

void ble_manager_init(void)
{
    NimBLEDevice::init(DEVICE_NAME);

    pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(&serverCallbacks);

    NimBLEService *pService = pServer->createService(SERVICE_UUID);

    // SSID Characteristic (Read/Write)
    NimBLECharacteristic *pSSIDChar = pService->createCharacteristic(
        CHAR_SSID_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE);
    pSSIDChar->setCallbacks(&characteristicCallbacks);

    // Password Characteristic (Write only)
    NimBLECharacteristic *pPassChar = pService->createCharacteristic(
        CHAR_PASSWORD_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE);
    pPassChar->setCallbacks(&characteristicCallbacks);

    NimBLECharacteristic *pSaveChar = pService->createCharacteristic(
        CHAR_STORE_UUID,
        NIMBLE_PROPERTY::WRITE);
    pSaveChar->setCallbacks(&characteristicCallbacks);

    pStatusChar = pService->createCharacteristic(
        CHAR_STATUS_UUID,
        NIMBLE_PROPERTY::READ);
    pStatusChar->setCallbacks(&characteristicCallbacks);

    char ssid[MAX_SSID_LEN + 1] = {0};
    char password[MAX_PASS_LEN + 1] = {0};

    size_t ssid_len = sizeof(ssid);
    esp_err_t err_ssid = nvs_get_string(KEY_WIFI_SSID, ssid, &ssid_len);
    if (err_ssid == ESP_OK)
    {
        config.ssid = ssid;
    }
    else
    {
        config.ssid = "";
    }

    size_t pass_len = sizeof(password);
    esp_err_t err_pass = nvs_get_string(KEY_WIFI_PASS, password, &pass_len);
    if (err_pass == ESP_OK)
    {
        config.password = password;
    }
    else
    {
        config.password = "";
    }

    pSSIDChar->setValue(config.ssid);
    pPassChar->setValue(config.password);

    // free(ssid);
    // free(password);

    // pService->start() is deprecated; services are started when the server is started.
    // https://github.com/h2zero/NimBLE-Arduino/issues/...
    // pService->start();

    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->setName(DEVICE_NAME);
    pAdvertising->addServiceUUID(pService->getUUID());
    pAdvertising->enableScanResponse(false);
    pAdvertising->setPreferredParams(0x06, 0x0C80);
    pAdvertising->start();

    Serial.println("BLE initialized, advertising...");
}

void ble_manager_stop(void)
{
    NimBLEDevice::getAdvertising()->stop();
    NimBLEDevice::deinit();
    Serial.println("BLE stopped");
}

void ble_manager_process(void)
{
    // Handle connection state changes
    if (device_connected && !old_device_connected)
    {
        old_device_connected = device_connected;
    }

    if (!device_connected && old_device_connected)
    {
        old_device_connected = device_connected;
        // Restart advertising
        NimBLEDevice::startAdvertising();
    }
}

bool ble_manager_is_connected(void)
{
    return device_connected;
}