#include "display_utils.h"
#include "../drivers/lcd/lcd.h"
#include <string.h>

void display_utils_show_boot_screen(void) {
    lcd_clear();
    lcd_print_centered(0, "Smart Attendance");
    lcd_print_centered(1, "System By 2016/5237");
    lcd_print_centered(2, "Initializing...");
}

void display_utils_show_error(const char* error) {
    lcd_clear();
    lcd_print(0, 0, "ERROR:");
    lcd_print(1, 0, error);
}

void display_utils_show_success(const char* message) {
    lcd_clear();
    lcd_print(0, 0, "SUCCESS:");
    lcd_print(1, 0, message);
}