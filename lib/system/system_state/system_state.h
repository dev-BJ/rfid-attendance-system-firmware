#ifndef SYSTEM_STATE_H
#define SYSTEM_STATE_H

#include <stdint.h>
#include <stdbool.h>
#include <Arduino.h>


#ifdef __cplusplus
extern "C" {
#endif

/* ==================== SYSTEM STATE ==================== */

typedef enum {
    MODE_ATTENDANCE,
    MODE_REGISTRATION
} SystemMode_t;

extern volatile SystemMode_t current_mode;
extern volatile bool mode_switch_requested;
extern SemaphoreHandle_t mode_mutex;

SystemMode_t system_get_mode(void);
void system_set_mode(SystemMode_t mode);
void system_request_mode_switch(void);

#ifdef __cplusplus
}
#endif

#endif // SYSTEM_STATE_H