#include "error_handler.h"
#include <Arduino.h>
#include <string.h>

static ErrorCode_t last_error = ERR_NONE;
static char error_message[64] = {0};

void error_handler_report(ErrorCode_t code, const char* message) {
    last_error = code;
    if (message) {
        strncpy(error_message, message, sizeof(error_message) - 1);
        error_message[sizeof(error_message) - 1] = '\0';
    }
    
    Serial.printf("ERROR [%d]: %s\n", code, message ? message : "Unknown");
}

ErrorCode_t error_handler_get_last(void) {
    return last_error;
}

const char* error_handler_get_message(void) {
    return error_message;
}