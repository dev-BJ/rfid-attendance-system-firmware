#include "time_utils.h"

uint32_t time_utils_get_unix_timestamp(void) {
    // Placeholder - would need NTP or RTC conversion
    return 0;
}

bool time_utils_is_same_day(uint32_t timestamp1, uint32_t timestamp2) {
    const uint32_t SECONDS_PER_DAY = 86400;
    return (timestamp1 / SECONDS_PER_DAY) == (timestamp2 / SECONDS_PER_DAY);
}

uint32_t time_utils_hours_diff(uint32_t timestamp1, uint32_t timestamp2) {
    uint32_t diff = (timestamp1 > timestamp2) ? 
                    (timestamp1 - timestamp2) : (timestamp2 - timestamp1);
    return diff / 3600;
}