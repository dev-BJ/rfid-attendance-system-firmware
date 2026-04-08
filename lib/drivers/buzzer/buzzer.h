#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void buzzer_init(uint8_t pin);
void buzzer_beep(uint16_t duration_ms);
void buzzer_beep_pattern(uint16_t on_ms, uint16_t off_ms, uint8_t count);
void buzzer_success(void);
void buzzer_error(void);

#ifdef __cplusplus
}
#endif

#endif // BUZZER_H