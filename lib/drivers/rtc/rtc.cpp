#include "rtc.h"
#include <Wire.h>
#include <RtcDS3231.h>

static RtcDS3231<TwoWire> rtc(Wire);
static bool initialized = false;

bool rtc_fn_init(void) {
    rtc.Begin();
    
    if (!rtc.IsDateTimeValid()) {
        // RTC lost power, set default time
        RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
        rtc.SetDateTime(compiled);
    }
    
    if (!rtc.GetIsRunning()) {
        rtc.SetIsRunning(true);
    }
    
    initialized = true;
    return true;
}

bool rtc_get_datetime(DateTime_t* dt) {
    if (!initialized || dt == NULL) return false;
    
    RtcDateTime now = rtc.GetDateTime();
    
    dt->year = now.Year();
    dt->month = now.Month();
    dt->day = now.Day();
    dt->hour = now.Hour();
    dt->minute = now.Minute();
    dt->second = now.Second();
    dt->weekday = now.DayOfWeek();
    
    return true;
}

bool rtc_set_time(uint16_t year, uint8_t month, uint8_t day,
                  uint8_t hour, uint8_t minute, uint8_t second) {
    if (!initialized) return false;
    
    RtcDateTime newTime(year, month, day, hour, minute, second);
    rtc.SetDateTime(newTime);
    
    return true;
}

bool rtc_is_valid(void) {
    if (!initialized) return false;
    return rtc.IsDateTimeValid();
}

uint32_t rtc_get_timestamp(void) {
    if (!initialized) return 0;
    
    RtcDateTime now = rtc.GetDateTime();
    return now.TotalSeconds();
}