#ifndef DISPLAY_UTILS_H
#define DISPLAY_UTILS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void display_utils_show_boot_screen(void);
void display_utils_show_error(const char* error);
void display_utils_show_success(const char* message);

#ifdef __cplusplus
}
#endif

#endif // DISPLAY_UTILS_H