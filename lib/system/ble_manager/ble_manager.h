#ifndef BLE_MANAGER_H
#define BLE_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
// #include <Arduino.h>
#include <string.h>
#include <string>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_SSID_LEN 32
#define MAX_PASS_LEN 64

struct Config {
    std::string ssid;
    std::string password;
};

void ble_manager_init(void);
void ble_manager_process(void);
bool ble_manager_is_connected(void);
void ble_manager_stop(void);

#ifdef __cplusplus
}
#endif

#endif // BLE_MANAGER_H