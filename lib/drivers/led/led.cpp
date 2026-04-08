#include "led.h"
#include <Arduino.h>

static uint8_t pins[2];
static bool initialized = false;

void led_init(uint8_t yellow_pin, uint8_t red_pin) {
    pins[YELLOW_LED] = yellow_pin;
    pins[RED_LED] = red_pin;
    
    pinMode(yellow_pin, OUTPUT);
    pinMode(red_pin, OUTPUT);
    
    digitalWrite(yellow_pin, LOW);
    digitalWrite(red_pin, LOW);
    
    initialized = true;
}

void led_set(Led_t led, bool state) {
    if (!initialized || led > RED_LED) return;
    digitalWrite(pins[led], state ? HIGH : LOW);
}

void led_toggle(Led_t led) {
    if (!initialized || led > RED_LED) return;
    digitalWrite(pins[led], !digitalRead(pins[led]));
}

void led_blink(Led_t led, uint16_t period_ms) {
    if (!initialized || led > RED_LED) return;
    
    static unsigned long last_toggle[2] = {0, 0};
    unsigned long now = millis();
    
    if (now - last_toggle[led] >= period_ms / 2) {
        led_toggle(led);
        last_toggle[led] = now;
    }
}

void led_all_off(void) {
    led_set(YELLOW_LED, false);
    led_set(RED_LED, false);
}