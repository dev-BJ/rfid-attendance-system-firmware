#include "buttons.h"
#include <Arduino.h>

static uint8_t pin_mode;
static uint8_t pin_save;
static volatile bool save_pressed_flag = false;

void buttons_init(uint8_t mode_pin, uint8_t save_pin) {
    pin_mode = mode_pin;
    pin_save = save_pin;
    
    pinMode(mode_pin, INPUT_PULLUP);
    pinMode(save_pin, INPUT_PULLUP);
}

bool buttons_mode_pressed(void) {
    return digitalRead(pin_mode) == HIGH;  // Active LOW, so pressed is HIGH
}

bool buttons_save_pressed(void) {
    return digitalRead(pin_save) == HIGH;  // Active LOW, so pressed is HIGH
}

bool buttons_save_was_pressed(void) {
    return save_pressed_flag;
}

void buttons_clear_save_flag(void) {
    save_pressed_flag = false;
}

// Can be called from ISR or main loop
void buttons_set_save_flag(void) {
    save_pressed_flag = true;
}