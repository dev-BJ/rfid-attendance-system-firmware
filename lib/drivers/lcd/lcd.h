#ifndef LCD_H
#define LCD_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool lcd_init(void);
void lcd_clear(void);
void lcd_print(uint8_t row, uint8_t col, const char* text);
void lcd_print_centered(uint8_t row, const char* text);
void lcd_update_line(uint8_t row, const char* text);  // New
void lcd_backlight(bool on);
void lcd_set_cursor(uint8_t row, uint8_t col);

#ifdef __cplusplus
}
#endif

#endif // LCD_H