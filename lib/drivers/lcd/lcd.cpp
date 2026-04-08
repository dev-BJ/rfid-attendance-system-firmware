#include "lcd.h"
#include <LiquidCrystal_I2C.h>

#define LCD_ADDR    0x27
#define LCD_COLS    20
#define LCD_ROWS    4

static LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);
static bool initialized = false;
static char last_line[LCD_ROWS][LCD_COLS + 1];

static void clear_cached_lines(void) {
    for (uint8_t r = 0; r < LCD_ROWS; ++r) {
        for (uint8_t c = 0; c < LCD_COLS; ++c) {
            last_line[r][c] = '\0';
        }
        last_line[r][LCD_COLS] = '\0';
    }
}

bool lcd_init(void) {
    lcd.init();
    lcd.backlight();
    lcd.clear();
    clear_cached_lines();
    initialized = true;
    return true;
}

void lcd_clear(void) {
    if (!initialized) return;
    lcd.clear();
    delay(10);  // Small delay to ensure clear is processed
}

void lcd_print(uint8_t row, uint8_t col, const char* text) {
    if (!initialized) return;
    if (row >= LCD_ROWS) return;
    lcd.setCursor(col, row);
    lcd.print(text);
}

void lcd_print_centered(uint8_t row, const char* text) {
    if (!initialized) return;
    if (row >= LCD_ROWS) return;
    
    size_t len = strlen(text);
    if (len >= LCD_COLS) {
        lcd.setCursor(0, row);
        lcd.print(text);
    } else {
        uint8_t col = (LCD_COLS - len) / 2;
        lcd.setCursor(col, row);
        lcd.print(text);
    }
}

void lcd_update_line(uint8_t row, const char* text) {
    if (!initialized) return;
    if (row >= LCD_ROWS || text == NULL) return;

    // Only redraw if text changed (supports row-optimized updates)
    if (strncmp(last_line[row], text, LCD_COLS) == 0) {
        return;
    }

    // Update cache
    strncpy(last_line[row], text, LCD_COLS);
    last_line[row][LCD_COLS] = '\0';

    // Clear row and print new content
    lcd.setCursor(0, row);
    for (uint8_t c = 0; c < LCD_COLS; ++c) {
        lcd.print(' ');
    }
    lcd.setCursor(0, row);
    lcd.print(text);
}

void lcd_backlight(bool on) {
    if (!initialized) return;
    if (on) {
        lcd.backlight();
    } else {
        lcd.noBacklight();
    }
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    if (!initialized) return;
    lcd.setCursor(col, row);
}