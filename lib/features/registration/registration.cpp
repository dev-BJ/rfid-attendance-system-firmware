#include "registration.h"
#include "rfid/rfid.h"
#include "lcd/lcd.h"
#include "led/led.h"
#include "buzzer/buzzer.h"
#include "buttons/buttons.h"
#include "device_id/device_id.h"
#include "csv_utils/csv_utils.h"
#include "display_utils/display_utils.h"
#include "system_state/system_state.h"
#include "sync/sync.h"
#include <Arduino.h>
#include <string.h>
#include <tuple>

#define LCD_DISPLAY_DELAY_MS 1500

static char pending_card_id[32] = {0};
static bool has_pending_card = false;
static bool card_being_processed = false;

void registration_init(void) {
    has_pending_card = false;
    pending_card_id[0] = '\0';
}

void registration_process(void) {
    // Check for save button press
    if (buttons_save_pressed() && has_pending_card) {
        delay(50);  // Simple debounce
        
        lcd_clear();
        lcd_print_centered(0, "Saving...");

        auto [status, parent_phone, matric_no, course_code] = sync_check_card(pending_card_id, device_id_get());

        Serial.print("Register Parent Phone Number: ");
        Serial.println(parent_phone.c_str());

        if (status == -1) {
            lcd_print_centered(1, "Err Occurred!");
            buzzer_error();
            delay(LCD_DISPLAY_DELAY_MS);

            // Return to attendance mode
            registration_cancel();
            system_set_mode(MODE_ATTENDANCE);
            return;
        } else if (status == 0) {
            lcd_print_centered(1, "NOT REGISTERED!");
            lcd_print_centered(2, "ON DATABASE");
            buzzer_error();
            delay(LCD_DISPLAY_DELAY_MS);

            // Return to attendance mode
            registration_cancel();
            system_set_mode(MODE_ATTENDANCE);
            return;
        }
        
        // Save to CSV
        if (csv_utils_register_card(pending_card_id, parent_phone.c_str(), matric_no.c_str(), course_code.c_str())) {
            led_set(YELLOW_LED, true);
            lcd_print_centered(1, "Card Registered!");
            buzzer_success();

            // sync_verify_card(pending_card_id, device_id_get());
            
            // Clear pending
            has_pending_card = false;
            pending_card_id[0] = '\0';
            
            delay(LCD_DISPLAY_DELAY_MS);
            led_set(YELLOW_LED, false);

        } else {
            lcd_print_centered(1, "Save Failed!");
            lcd_print_centered(2, "REGISTER ON WEBAPP");
            lcd_print_centered(3, "THEN TRY AGAIN");
    
            led_set(RED_LED, true);
            buzzer_error();
            delay(LCD_DISPLAY_DELAY_MS);
            led_set(RED_LED, false);
        }
        
        // Return to attendance mode
        registration_cancel();
        system_set_mode(MODE_ATTENDANCE);
        return;
    }
    
    if (card_being_processed || has_pending_card) return;
    
    // Check for card
    if (!rfid_is_card_present()) {
        return;
    }
    
    card_being_processed = true;
    
    CardUID_t card;
    if (!rfid_read_card(&card)) {
        rfid_halt();
        card_being_processed = false;
        return;
    }
    
    char card_id[32];
    uid_to_string(&card, card_id, sizeof(card_id));
    
    // Check if already registered
    if (csv_utils_is_card_registered(card_id)) {
        lcd_clear();
        lcd_print_centered(0, "ALREADY REGISTERED");
        lcd_print_centered(1, card_id);
        
        led_set(RED_LED, true);
        buzzer_error();
        
        delay(LCD_DISPLAY_DELAY_MS);
        led_set(RED_LED, false);
        
        rfid_halt();
        card_being_processed = false;
        system_set_mode(MODE_ATTENDANCE);
        return;
    }
    
    // New card - store pending
    strncpy(pending_card_id, card_id, sizeof(pending_card_id) - 1);
    has_pending_card = true;
    
    // Display info
    lcd_clear();
    lcd_print_centered(0, "NEW CARD DETECTED");
    
    char line[21];
    snprintf(line, sizeof(line), "Dev:%s", device_id_get());
    lcd_print_centered(1, line);
    
    snprintf(line, sizeof(line), "Card:%s", card_id);
    lcd_print_centered(2, line);
    
    lcd_print_centered(3, "Press SAVE button");
    
    led_set(YELLOW_LED, true);
    buzzer_success();
    
    rfid_halt();
    card_being_processed = false;
    led_set(YELLOW_LED, false);
}

void registration_cancel(void) {
    has_pending_card = false;
    pending_card_id[0] = '\0';
}
