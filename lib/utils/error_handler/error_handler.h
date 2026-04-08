#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ERR_NONE = 0,
    ERR_SD_INIT_FAILED,
    ERR_RTC_INIT_FAILED,
    ERR_RFID_INIT_FAILED,
    ERR_LCD_INIT_FAILED,
    ERR_NVS_INIT_FAILED,
    ERR_WIFI_CONNECT_FAILED,
    ERR_SYNC_FAILED
} ErrorCode_t;

void error_handler_report(ErrorCode_t code, const char* message);
ErrorCode_t error_handler_get_last(void);
const char* error_handler_get_message(void);

#ifdef __cplusplus
}
#endif

#endif // ERROR_HANDLER_H