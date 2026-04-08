#include "system_state.h"

volatile SystemMode_t current_mode = MODE_ATTENDANCE;
volatile bool mode_switch_requested = false;
SemaphoreHandle_t mode_mutex = NULL;

SystemMode_t system_get_mode(void) {
    SystemMode_t mode;
    xSemaphoreTake(mode_mutex, portMAX_DELAY);
    mode = current_mode;
    xSemaphoreGive(mode_mutex);
    return mode;
}

void system_set_mode(SystemMode_t mode) {
    xSemaphoreTake(mode_mutex, portMAX_DELAY);
    current_mode = mode;
    xSemaphoreGive(mode_mutex);
}