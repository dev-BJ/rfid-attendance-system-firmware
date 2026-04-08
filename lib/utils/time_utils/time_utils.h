#ifndef TIME_UTILS_H
#define TIME_UTILS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t time_utils_get_unix_timestamp(void);
bool time_utils_is_same_day(uint32_t timestamp1, uint32_t timestamp2);
uint32_t time_utils_hours_diff(uint32_t timestamp1, uint32_t timestamp2);

#ifdef __cplusplus
}
#endif

#endif // TIME_UTILS_H