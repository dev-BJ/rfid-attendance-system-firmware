#include "attendance.h"
#include "rfid/rfid.h"
#include "lcd/lcd.h"
#include "led/led.h"
#include "buzzer/buzzer.h"
#include "rtc/rtc.h"
#include "device_id/device_id.h"
#include "csv_utils/csv_utils.h"
#include "sync/sync.h"
#include "wifi_manager/wifi_manager.h"
#include "sdcard/sdcard.h"
#include "time_utils/time_utils.h"
#include <Arduino.h>
#include <string.h>

#define DUPLICATE_CHECK_HOURS 24
#define LCD_DISPLAY_DELAY_MS 1500

bool card_being_processed = false;

static bool attendance_cache_pending(const char *card_id, const char *date, const char *time)
{

    if (!sdcard_exists(FILE_PENDING_ATTENDANCE)) {
        File file = sdcard_open(FILE_PENDING_ATTENDANCE, FILE_WRITE);
        if (file) {
            file.println("card_id,date,time,device_id");
            file.close();
            Serial.println("Created attendance_pending.csv");
        }
    }

    File file = sdcard_open(FILE_PENDING_ATTENDANCE, FILE_APPEND);
    if (!file)
    {
        return false;
    }

    file.print(card_id);
    file.print(",");
    file.print(date);
    file.print(",");
    file.print(time);
    file.print(",");
    file.println(device_id_get());
    file.close();

    Serial.printf("Pending attendance recorded: %s %s %s\n", card_id, date, time);
    return true;
}

static bool attendance_sync_pending(void)
{
    if (!wifi_manager_is_connected())
    {
        // Serial.println("No wifi");
        return false;
    }

    if (!sdcard_exists(FILE_PENDING_ATTENDANCE))
    {
        // Serial.println("No pending file");
        return false;
    }

    File pending = sdcard_open(FILE_PENDING_ATTENDANCE, FILE_READ);
    if (!pending)
    {
        // Serial.println("Pending attendance exists");
        return false;
    }

    File temp = sdcard_open("/attendance_pending.tmp", FILE_WRITE);
    if (!temp)
    {
        pending.close();
        return false;
    }

    temp.println("card_id,date,time,device_id");
    pending.readStringUntil('\n');

    bool all_synced = true;

    while (pending.available())
    {
        String line = pending.readStringUntil('\n');
        line.trim();
        if (line.length() == 0)
        {
            continue;
        }

        int first_comma = line.indexOf(',');
        int second_comma = line.indexOf(',', first_comma + 1);
        int third_comma = line.indexOf(',', second_comma + 1);

        if (first_comma <= 0 || second_comma <= first_comma || third_comma <= second_comma)
        {
            temp.println(line);
            all_synced = false;
            continue;
        }

        String card_id = line.substring(0, first_comma);
        String date = line.substring(first_comma + 1, second_comma);
        String time = line.substring(second_comma + 1, third_comma);

        if (!sync_send_attendance(card_id.c_str(), date.c_str(), time.c_str()))
        {
            temp.println(line);
            all_synced = false;
        }
    }

    pending.close();
    temp.close();

    if (all_synced) {
        sdcard_remove(FILE_PENDING_ATTENDANCE);
        sdcard_remove("/attendance_pending.tmp");
        Serial.println("Deleted pending attendance - NO MORE CONTENT");
        return true;
    }

    if (!all_synced)
    {
        sdcard_remove("/attendance_pending.tmp");
        return true;
    }

    // File remaining = sdcard_open("/attendance_pending.tmp", FILE_READ);
    // if (!remaining)
    // {
    //     return false;
    // }

    // File restored = sdcard_open(FILE_PENDING_ATTENDANCE, FILE_WRITE);
    // if (!restored)
    // {
    //     remaining.close();
    //     return false;
    // }

    // restored.println("card_id,date,time,device_id"); // added pending attendance header

    // while (remaining.available())
    // {
    //     restored.write(remaining.read());
    // }

    // remaining.close();
    // restored.close();
    // sdcard_remove("/attendance_pending.tmp");

    return true;
}

void attendance_sync_task(void *param)
{
    Serial.println("Attendance SYNC started");
    for (;;)
    {
        if (wifi_manager_is_connected())
        {
            attendance_sync_pending();
        }
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}

void attendance_init(void)
{
    // Initialization if needed
    // select_rfid();  // Ensure RFID is selected by default
    xTaskCreatePinnedToCore(attendance_sync_task, "AttendanceSync", 4096, NULL, 5, NULL, 1);
}

void attendance_process(void)
{
    if (card_being_processed)
        return;

    // Check for card
    if (!rfid_is_card_present())
    {
        return;
    }

    card_being_processed = true;

    CardUID_t card;
    if (!rfid_read_card(&card))
    {
        rfid_halt();
        card_being_processed = false;
        return;
    }

    char card_id[32];
    uid_to_string(&card, card_id, sizeof(card_id));

    Serial.printf("Card scanned: %s\n", card_id);

    // Check if registered
    if (!attendance_is_registered(card_id))
    {
        // Card not registered
        lcd_clear();
        lcd_print_centered(0, "CARD NOT REGISTERED");
        lcd_print_centered(1, card_id);

        led_set(RED_LED, true);
        buzzer_error();

        delay(LCD_DISPLAY_DELAY_MS);
        led_set(RED_LED, false);

        // select_rfid();  // Ensure RFID is selected for next operation
        rfid_halt();
        card_being_processed = false;
        return;
    }

    // Check for duplicate (24 hours)
    if (attendance_check_duplicate(card_id))
    {
        // Duplicate entry
        lcd_clear();
        lcd_print_centered(0, "ALREADY RECORDED");
        lcd_print_centered(1, "Today");
        lcd_print_centered(2, card_id);

        led_set(RED_LED, true);
        buzzer_error();

        delay(LCD_DISPLAY_DELAY_MS);
        led_set(RED_LED, false);

        // select_rfid();  // Ensure RFID is selected for next operation
        rfid_halt();
        card_being_processed = false;
        return;
    }

    // Record attendance
    if (attendance_record(card_id))
    {
        // Success
        DateTime_t dt;
        rtc_get_datetime(&dt);

        lcd_clear();
        lcd_print_centered(0, "ATTENDANCE RECORDED");
        lcd_print_centered(1, card_id);

        char time_str[16];
        snprintf(time_str, sizeof(time_str), "%02d:%02d:%02d", dt.hour, dt.minute, dt.second);
        lcd_print_centered(2, time_str);

        led_set(YELLOW_LED, true);
        buzzer_success();

        delay(LCD_DISPLAY_DELAY_MS);
        led_set(YELLOW_LED, false);
    }
    else
    {
        // Failed to record
        lcd_clear();
        lcd_print_centered(0, "RECORDING FAILED");
        lcd_print_centered(1, "Check SD Card");

        led_set(RED_LED, true);
        buzzer_error();

        delay(LCD_DISPLAY_DELAY_MS);
        led_set(RED_LED, false);
    }

    // select_rfid();  // Ensure RFID is selected for next operation
    rfid_halt();
    card_being_processed = false;
}

bool attendance_record(const char *card_id)
{
    DateTime_t dt;
    if (!rtc_get_datetime(&dt))
    {
        return false;
    }

    char date_str[16];
    char time_str[16];

    snprintf(date_str, sizeof(date_str), "%04d-%02d-%02d", dt.year, dt.month, dt.day);
    snprintf(time_str, sizeof(time_str), "%02d:%02d:%02d", dt.hour, dt.minute, dt.second);

    bool synced = false;
    if (wifi_manager_is_connected())
    {
        synced = sync_send_attendance(card_id, date_str, time_str);
    }

    if (!synced && !attendance_cache_pending(card_id, date_str, time_str))
    {
        return false;
    }

    return csv_utils_append_attendance(card_id, date_str, time_str, device_id_get());
}

bool attendance_check_duplicate(const char *card_id)
{
    DateTime_t dt;
    if (!rtc_get_datetime(&dt))
    {
        return false;
    }

    char today[16];
    snprintf(today, sizeof(today), "%04d-%02d-%02d", dt.year, dt.month, dt.day);

    // select_sdcard();  // Ensure SD card is selected for file operations
    return csv_utils_check_attendance_today(card_id, today);
}

bool attendance_is_registered(const char *card_id)
{
    // select_sdcard();  // Ensure SD card is selected for file operations
    return csv_utils_is_card_registered(card_id);
}
