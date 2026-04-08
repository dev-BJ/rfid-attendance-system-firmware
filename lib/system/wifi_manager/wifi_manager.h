#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void wifi_manager_init(void);
void wifi_manager_process(void);
bool wifi_manager_is_connected(void);
bool wifi_manager_connect(const char* ssid, const char* password);
void wifi_manager_disconnect(void);
int wifi_manager_get_rssi(void);
const char* wifi_manager_get_ip(void);

#ifdef __cplusplus
}
#endif

#endif // WIFI_MANAGER_H