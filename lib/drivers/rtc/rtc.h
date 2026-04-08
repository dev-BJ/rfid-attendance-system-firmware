#ifndef RTC_H
#define RTC_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t weekday;
} DateTime_t;

bool rtc_fn_init(void);
bool rtc_get_datetime(DateTime_t* dt);
bool rtc_set_time(uint16_t year, uint8_t month, uint8_t day,
                  uint8_t hour, uint8_t minute, uint8_t second);
bool rtc_is_valid(void);
uint32_t rtc_get_timestamp(void);

#ifdef __cplusplus
}
#endif

#endif // RTC_H