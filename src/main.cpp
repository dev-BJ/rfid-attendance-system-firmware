/*
 * Smart RFID Attendance System - FUNNAB
 * ESP32 DevKit V1 Firmware
 * 
 * Hardware Components:
 * - ESP32 DevKit V1
 * - 20x4 LCD I2C (GPIO21-SDA, GPIO22-SCL)
 * - DS3231 RTC (Shared I2C)
 * - MFRC522 RFID (GPIO5-SS, GPIO18-SCK, GPIO23-MOSI, GPIO19-MISO, GPIO25-RST)
 * - MicroSD (GPIO4-CS, Shared SPI)
 * - Buzzer (GPIO13)
 * - LEDs: Yellow(GPIO26), Red(GPIO27)
 * - Buttons: Mode(GPIO2), Save(GPIO15)
 */

#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// #include "drivers/lcd/lcd.h"
// #include "drivers/rtc/rtc.h"
// #include "drivers/rfid/rfid.h"
// #include "drivers/sdcard/sdcard.h"
// #include "drivers/buzzer/buzzer.h"
// #include "drivers/led/led.h"
// #include "drivers/buttons/buttons.h"
// #include "system/wifi_manager/wifi_manager.h"
// #include "system/ble_manager/ble_manager.h"
// #include "system/nvs_manager/nvs_manager.h"
// #include "system/device_id/device_id.h"
// #include "features/attendance/attendance.h"
// #include "features/registration/registration.h"
// #include "features/sync/sync.h"
// #include "utils/display_utils/display_utils.h"
// #include "utils/error_handler/error_handler.h"
// #include "utils/time_utils/time_utils.h"

#include "lcd/lcd.h"
#include "rtc/rtc.h"
#include "rfid/rfid.h"
#include "sdcard/sdcard.h"
#include "buzzer/buzzer.h"
#include "led/led.h"
#include "buttons/buttons.h"
#include "wifi_manager/wifi_manager.h"
#include "ble_manager/ble_manager.h"
#include "nvs_manager/nvs_manager.h"
#include "device_id/device_id.h"
#include "attendance/attendance.h"
#include "registration/registration.h"
#include "sync/sync.h"
#include "display_utils/display_utils.h"
#include "error_handler/error_handler.h"
#include "time_utils/time_utils.h"
#include "csv_utils/csv_utils.h"
#include "system_state/system_state.h"

/* ==================== CONFIGURATION ==================== */

// Pin definitions
#define PIN_LCD_SDA         21
#define PIN_LCD_SCL         22
#define PIN_RFID_SS         5
#define PIN_RFID_RST        25
#define PIN_SD_CS           4
#define PIN_SPI_SCK         18
#define PIN_SPI_MOSI        23
#define PIN_SPI_MISO        19
#define PIN_BUZZER          13
#define PIN_LED_YELLOW      27
#define PIN_LED_RED         26
#define PIN_BTN_MODE        2
#define PIN_BTN_SAVE        15

// SPI Bus Handle for sharing between RFID and SD
SPIClass* hspi = NULL;

/* ==================== FORWARD DECLARATIONS ==================== */

static void init_system(void);
static void create_tasks(void);
static void mode_switch_task(void* pvParameters);
static void connectivity_task(void* pvParameters);
static void main_loop_task(void* pvParameters);
static void lcd_update_task(void* pvParameters);
static void handle_mode_switch(void);
static void IRAM_ATTR on_mode_button_isr(void);
static void show_default_display(void);
static void init_display(void);

/* ==================== SETUP ==================== */

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println(F("\n\n========================================"));
    Serial.println(F("  Smart RFID Attendance System - FUNNAB"));
    Serial.println(F("========================================\n"));
    
    init_system();
    create_tasks();
    
    // Delete setup task
    vTaskDelete(NULL);
}

void loop() {
    // Empty - FreeRTOS handles everything
}

/* ==================== INITIALIZATION ==================== */

static void init_system(void) {
    esp_err_t ret;
    
    // Initialize NVS first (required for WiFi and device ID)
    ret = nvs_manager_init();
    if (ret != ESP_OK) {
        error_handler_report(ERR_NVS_INIT_FAILED, "NVS init failed");
    }

    // nvs_erase_all_fn();
    
    // Initialize device ID
    device_id_init();
    
    // Initialize LCD (will initialize I2C internally)
    if (!lcd_init()) {
        error_handler_report(ERR_LCD_INIT_FAILED, "LCD init failed");
    }
    
    lcd_clear();
    lcd_print(0, 0, "Initializing...");

    SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);

    pinMode(PIN_RFID_SS, OUTPUT);
    pinMode(PIN_SD_CS, OUTPUT);
    digitalWrite(PIN_RFID_SS, HIGH);
    digitalWrite(PIN_SD_CS, HIGH);

    // Initialize SD card on shared SPI
    if (!sdcard_init(PIN_SD_CS, hspi)) {
        error_handler_report(ERR_SD_INIT_FAILED, "SD Card Error");
        lcd_print(2, 0, "SD Card Error!");
    }

    // Initialize RFID first (before SD card)
    if (!rfid_init(PIN_RFID_SS, PIN_RFID_RST, hspi)) {
        error_handler_report(ERR_RFID_INIT_FAILED, "RFID init failed");
        lcd_print(1, 0, "RFID Error!");
    }
    
    // Initialize RTC
    if (!rtc_fn_init()) {
        error_handler_report(ERR_RTC_INIT_FAILED, "RTC not found");
        lcd_print(3, 0, "RTC Error!");
    }
    
    // Initialize indicators
    led_init(PIN_LED_YELLOW, PIN_LED_RED);
    buzzer_init(PIN_BUZZER);
    
    // Initialize buttons with interrupts
    buttons_init(PIN_BTN_MODE, PIN_BTN_SAVE);
    attachInterrupt(digitalPinToInterrupt(PIN_BTN_MODE), on_mode_button_isr, FALLING);
    
    // Create mode mutex
    mode_mutex = xSemaphoreCreateMutex();
    
    // Initialize BLE
    ble_manager_init();
    
    // Initialize WiFi manager (will connect if credentials exist)
    wifi_manager_init();
    
    // Initialize feature modules
    attendance_init();
    registration_init();
    sync_init();
    
    // Setup CSV files if needed
    csv_utils_init_files();
    // csv_utils_remove_files();
    
    lcd_clear();
    Serial.println(F("System initialization complete"));

    // Show initial display
    init_display();
    delay(3000);
    lcd_clear();
}

static void create_tasks(void) {
    // Mode switch handler task (high priority for responsive UI)
    xTaskCreatePinnedToCore(
        mode_switch_task,
        "ModeSwitch",
        4096,
        NULL,
        3,
        NULL,
        1
    );
    
    // Connectivity task (WiFi, BLE, Sync)
    xTaskCreatePinnedToCore(
        connectivity_task,
        "Connectivity",
        8192,
        NULL,
        0,
        NULL,
        0
    );
    
    // Main application loop task
    xTaskCreatePinnedToCore(
        main_loop_task,
        "MainLoop",
        8192,
        NULL,
        2,
        NULL,
        1
    );

    // Main application loop task
    xTaskCreatePinnedToCore(
        lcd_update_task,
        "LCDUpdate",
        4096,
        NULL,
        1,
        NULL,
        1
    );
}

/* ==================== INTERRUPT HANDLERS ==================== */

static void IRAM_ATTR on_mode_button_isr(void) {
    static unsigned long last_interrupt_time = 0;
    unsigned long interrupt_time = xTaskGetTickCountFromISR();
    
    // Debounce: 300ms
    if (interrupt_time - last_interrupt_time > pdMS_TO_TICKS(300)) {
        mode_switch_requested = true;
        last_interrupt_time = interrupt_time;
    }
}

/* ==================== TASKS ==================== */

static void mode_switch_task(void* pvParameters) {
    (void)pvParameters;
    
    for (;;) {
        if (mode_switch_requested) {
            mode_switch_requested = false;
            handle_mode_switch();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void connectivity_task(void* pvParameters) {
    (void)pvParameters;
    TickType_t last_wake_time = xTaskGetTickCount();
    
    for (;;) {
        // Handle BLE events
        ble_manager_process();
        
        // Handle WiFi connection state
        wifi_manager_process();
        
        // Periodic sync (every 30 seconds if connected)
        static uint8_t sync_counter = 0;
        if (++sync_counter >= 30) {
            sync_counter = 0;
            if (wifi_manager_is_connected()) {
                sync_process();
            }
        }
        
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(1000));
    }
}

static void main_loop_task(void* pvParameters) {
    
    for (;;) {
        SystemMode_t mode;
        
        xSemaphoreTake(mode_mutex, portMAX_DELAY);
        mode = current_mode;
        xSemaphoreGive(mode_mutex);
        
        switch (mode) {
            case MODE_ATTENDANCE:
                attendance_process();
                break;
                
            case MODE_REGISTRATION:
                registration_process();
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void lcd_update_task(void* pvParameters) {

    while (true) {
        SystemMode_t mode;
        
        xSemaphoreTake(mode_mutex, portMAX_DELAY);
        mode = current_mode;
        xSemaphoreGive(mode_mutex);
        // Show initial display
        if (mode == MODE_ATTENDANCE && !card_being_processed) {
            show_default_display();
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* ==================== MODE MANAGEMENT ==================== */

static void handle_mode_switch(void) {
    xSemaphoreTake(mode_mutex, portMAX_DELAY);
    
    if (current_mode == MODE_ATTENDANCE) {
        current_mode = MODE_REGISTRATION;
        lcd_clear();
        lcd_print(0, 0, "REGISTRATION MODE");
        lcd_print(1, 0, "Scan new card...");
        buzzer_beep(100);
        led_set(YELLOW_LED, false);
        led_set(RED_LED, false);
    } else {
        current_mode = MODE_ATTENDANCE;
        registration_cancel();  // Cancel any pending registration
        show_default_display();
        buzzer_beep(100);
        led_set(YELLOW_LED, false);
        led_set(RED_LED, false);
    }
    
    xSemaphoreGive(mode_mutex);
    
    Serial.printf("Mode switched to: %s\n", 
        current_mode == MODE_ATTENDANCE ? "ATTENDANCE" : "REGISTRATION");
}

/* ==================== DISPLAY ==================== */

static void init_display(void) {
    lcd_clear();
    lcd_print_centered(0, "Smart Attendance");
    lcd_print_centered(1, "System");
    lcd_print_centered(2, "By");
    lcd_print_centered(3, "2016/8237");
}

static const char* wifi_rssi_to_bars(int rssi) {
    // 5-step bar representation
    if (rssi >= -50) return "#####"; // excellent
    if (rssi >= -60) return "####-"; // good
    if (rssi >= -70) return "###--"; // fair
    if (rssi >= -80) return "##---"; // weak
    if (rssi >= -90) return "#----"; // very weak
    return "-----";              // no signal
}

static void show_default_display(void) {
    lcd_clear();

    char line[21];

    // Line 1: Mode and WiFi status
    bool wconnected = wifi_manager_is_connected();
    int rssi = wifi_manager_get_rssi();
    const char* status_char = wconnected ? "WiFi" : "X";
    const char* bars = wconnected ? wifi_rssi_to_bars(rssi) : "-----";
    // snprintf(line, sizeof(line), "ATT [%s] %s %ddBm", status_char, bars, rssi);
    snprintf(line, sizeof(line), "[%s] %s", status_char, bars);
    lcd_print(0, 0, line);

    // Line 1: Mode
    lcd_print_centered(1, "ATTENDANCE MODE");

    // Line 2: Date/Time
    DateTime_t dt;
    rtc_get_datetime(&dt);
    snprintf(line, sizeof(line), "%02d/%02d %02d:%02d", 
        dt.day, dt.month, dt.hour, dt.minute);
    lcd_print_centered(2, line);

    // Line 4: Subtitle with device ID
    // snprintf(line, sizeof(line), "Dev: %s", device_id_get());
    lcd_print_centered(3, "FUNNAB");
}

/* ==================== RTC HELPER (PRD Section 16) ==================== */

void rtc_set_datetime(int year, int month, int day,
                      int hour, int minute, int second) {
    rtc_set_time(year, month, day, hour, minute, second);
}

/* ==================== UTILITY EXPORTS ==================== */

SPIClass* system_get_spi(void) {
    return hspi;
}

int system_get_rfid_ss(void) {
    return PIN_RFID_SS;
}

int system_get_sd_cs(void) {
    return PIN_SD_CS;
}