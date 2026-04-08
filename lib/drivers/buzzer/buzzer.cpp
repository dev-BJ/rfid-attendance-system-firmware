#include "buzzer.h"
#include <Arduino.h>

static uint8_t buzzer_pin;
static bool initialized = false;

void buzzer_init(uint8_t pin) {
    buzzer_pin = pin;
    pinMode(buzzer_pin, OUTPUT);
    digitalWrite(buzzer_pin, LOW);
    initialized = true;
}

void buzzer_beep(uint16_t duration_ms) {
    if (!initialized) return;
    
    digitalWrite(buzzer_pin, HIGH);
    delay(duration_ms);
    digitalWrite(buzzer_pin, LOW);
}

void buzzer_beep_pattern(uint16_t on_ms, uint16_t off_ms, uint8_t count) {
    if (!initialized) return;
    
    for (uint8_t i = 0; i < count; i++) {
        digitalWrite(buzzer_pin, HIGH);
        delay(on_ms);
        digitalWrite(buzzer_pin, LOW);
        if (i < count - 1) {
            delay(off_ms);
        }
    }
}

void buzzer_success(void) {
    // Short single beep
    buzzer_beep(100);
}

void buzzer_error(void) {
    // Double beep
    buzzer_beep_pattern(100, 100, 2);
}