#ifndef LED_H
#define LED_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    YELLOW_LED = 0,
    RED_LED = 1
} Led_t;

void led_init(uint8_t yellow_pin, uint8_t red_pin);
void led_set(Led_t led, bool state);
void led_toggle(Led_t led);
void led_blink(Led_t led, uint16_t period_ms);
void led_all_off(void);

#ifdef __cplusplus
}
#endif

#endif // LED_H