#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void buttons_init(uint8_t mode_pin, uint8_t save_pin);
bool buttons_mode_pressed(void);
bool buttons_save_pressed(void);
bool buttons_save_was_pressed(void);
void buttons_clear_save_flag(void);

#ifdef __cplusplus
}
#endif

#endif // BUTTONS_H