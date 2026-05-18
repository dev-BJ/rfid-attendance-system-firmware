#include "csv_utils.h"
#include "sdcard/sdcard.h"
#include "rtc/rtc.h"
#include <Arduino.h>
#include <string.h>

void csv_utils_init_files(void) {
    // Create registered_cards.csv if not exists
    if (!sdcard_exists(FILE_REGISTERED_CARDS)) {
        File file = sdcard_open(FILE_REGISTERED_CARDS, FILE_WRITE);
        if (file) {
            file.println("card_id,parent_phone,matric_no,course_code,registration_time");
            file.close();
            Serial.println("Created registered_cards.csv");
        }
    }
    
    // Create attendance_log.csv if not exists
    if (!sdcard_exists(FILE_ATTENDANCE_LOG)) {
        File file = sdcard_open(FILE_ATTENDANCE_LOG, FILE_WRITE);
        if (file) {
            file.println("card_id,date,time,device_id");
            file.close();
            Serial.println("Created attendance_log.csv");
        }
    }

    if (!sdcard_exists(FILE_PENDING_ATTENDANCE)) {
        File file = sdcard_open(FILE_PENDING_ATTENDANCE, FILE_WRITE);
        if (file) {
            file.println("card_id,date,time,device_id");
            file.close();
            Serial.println("Created attendance_pending.csv");
        }
    }
}

void csv_utils_remove_files(void) {
    if (sdcard_exists(FILE_REGISTERED_CARDS)) {
        sdcard_remove(FILE_REGISTERED_CARDS);
        Serial.println("Deleted registered_cards.csv");
    }

    if (sdcard_exists(FILE_ATTENDANCE_LOG)) {
        sdcard_remove(FILE_ATTENDANCE_LOG);
        Serial.println("Deleted attendance_logs.csv");
    }

    if (sdcard_exists(FILE_PENDING_ATTENDANCE)) {
        sdcard_remove(FILE_PENDING_ATTENDANCE);
        Serial.println("Deleted attendance_pending.csv");
    }
}

bool csv_utils_is_card_registered(const char* card_id) {
    File file = sdcard_open(FILE_REGISTERED_CARDS, FILE_READ);
    if (!file) return false;
    
    // Skip header
    file.readStringUntil('\n');
    
    while (file.available()) {
        String line = file.readStringUntil('\n');
        if (line.length() == 0) continue;
        
        int comma = line.indexOf(',');
        if (comma > 0) {
            String registered_id = line.substring(0, comma);
            registered_id.trim();
            if (registered_id.equalsIgnoreCase(card_id)) {
                file.close();
                return true;
            }
        }
    }
    
    file.close();
    return false;
}

std::tuple<std::string, std::string, std::string> csv_utils_fetch_id_data(const char* card_id) {
    File file = sdcard_open(FILE_REGISTERED_CARDS, FILE_READ);
    if (!file) return {"", "", ""};
    
    // Skip header
    file.readStringUntil('\n');
    
    while (file.available()) {
        String line = file.readStringUntil('\n');
        if (line.length() == 0) continue;
        
        int comma = line.indexOf(',');
        int secondComma = line.indexOf(',', comma + 1);
        int thirdComma = line.indexOf(',', secondComma + 1);
        int fourthComma = line.indexOf(',', thirdComma + 1);

        if (comma > 0) {
            String registered_id = line.substring(0, comma);
            registered_id.trim();
            if (registered_id.equalsIgnoreCase(card_id)) {
                file.close();
                std::string parent_phone = line.substring(comma + 1, secondComma).c_str();
                std::string matric_no = line.substring(secondComma + 1, thirdComma).c_str();
                std::string course_code = line.substring(thirdComma + 1, fourthComma).c_str();
                return {parent_phone, matric_no, course_code};
            }
        }
    }
    
    file.close();
    return {"", "", ""};
}

bool csv_utils_register_card(const char* card_id, const char* parent_phone, const char* matric_no, const char* course_code) {
    // Check if already registered
    bool is_registered = csv_utils_is_card_registered(card_id);
    
    if (is_registered) {
        return true;
    }
    
    File file = sdcard_open(FILE_REGISTERED_CARDS, FILE_APPEND);
    if (!file) return false;
    
    // Get current timestamp
    DateTime_t dt;
    rtc_get_datetime(&dt);
    
    char timestamp[32];
    snprintf(timestamp, sizeof(timestamp), "%04d-%02d-%02d %02d:%02d:%02d",
             dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
    
    file.print(card_id);
    file.print(",");
    file.print(parent_phone);
    file.print(",");
    file.print(matric_no);
    file.print(",");
    file.print(course_code);
    file.print(",");
    file.println(timestamp);
    file.close();
    
    Serial.printf("Registered card: %s\n", card_id);
    return true;
}

bool csv_utils_append_attendance(const char* card_id, const char* date, 
                                  const char* time, const char* device_id) {
    File file = sdcard_open(FILE_ATTENDANCE_LOG, FILE_APPEND);
    if (!file) return false;
    
    file.print(card_id);
    file.print(",");
    file.print(date);
    file.print(",");
    file.print(time);
    file.print(",");
    file.println(device_id);
    file.close();
    
    Serial.printf("Attendance recorded: %s %s %s\n", card_id, date, time);
    return true;
}

bool csv_utils_check_attendance_today(const char* card_id, const char* date) {
    File file = sdcard_open(FILE_ATTENDANCE_LOG, FILE_READ);
    if (!file) return false;
    
    // Skip header
    file.readStringUntil('\n');
    
    while (file.available()) {
        String line = file.readStringUntil('\n');
        if (line.length() == 0) continue;
        
        // Parse: card_id,date,time,device_id
        int first_comma = line.indexOf(',');
        int second_comma = line.indexOf(',', first_comma + 1);
        
        if (first_comma > 0 && second_comma > first_comma) {
            String record_card = line.substring(0, first_comma);
            String record_date = line.substring(first_comma + 1, second_comma);
            
            record_card.trim();
            record_date.trim();
            
            if (record_card.equalsIgnoreCase(card_id) && 
                record_date.equals(date)) {
                file.close();
                return true;  // Found duplicate for today
            }
        }
    }
    
    file.close();
    return false;
}
