#include "sdcard.h"
#include <SPI.h>
// #include "rfid/rfid.h"  // For bus release before SD access

// External declaration to release RFID bus before SD operations
// extern void rfid_release_bus(void);

static uint8_t pin_cs;
static SPIClass* spi_bus;
static bool mounted = false;

bool sdcard_init(uint8_t cs_pin, SPIClass* spi) {
    pin_cs = cs_pin;
    spi_bus = spi;
    
    sdcard_select();  // Select initially (CS high)
    
    // SD card initialization with shared SPI bus
    // If spi_bus is provided, use it; otherwise use default SPI
    if (spi_bus != NULL) {
        if (!SD.begin(pin_cs, *spi_bus)) {
            sdcard_deselect();
            return false;
        }
    } else {
        if (!SD.begin(pin_cs)) {
            sdcard_deselect();
            return false;
        }
    }
    
    mounted = true;
    sdcard_deselect();  // Deselect after initialization
    return true;
}

bool sdcard_is_mounted(void) {
    return mounted;
}

File sdcard_open(const char* path, const char* mode) {
    sdcard_select();
    if (!mounted) {
        sdcard_deselect();
        return File();
    }
    
    File file = SD.open(path, mode);
    sdcard_deselect();

    return file;
}

bool sdcard_remove(const char* path) {
    sdcard_select();
    return SD.remove(path);
    sdcard_deselect();
}

bool sdcard_exists(const char* path) {
    sdcard_select();
    if (!mounted) {
        sdcard_deselect();
        return false;
    }

    bool exists = SD.exists(path);
    sdcard_deselect();

    return exists;
}

bool sdcard_mkdir(const char* path) {
    sdcard_select();
    if (!mounted) {
        sdcard_deselect();
        return false;
    }
    bool result = SD.mkdir(path);
    sdcard_deselect();

    return result;
}

bool sdcard_rename(const char* pathFrom, const char* pathTo) {
    sdcard_select();
    if (!mounted) {
        sdcard_deselect();
        return false;
    }
    bool result = SD.rename(pathFrom, pathTo);
    sdcard_deselect();

    return result;
}

size_t sdcard_get_free_space(void) {
    // Simplified - returns 0 if not available
    return 0;
}

void sdcard_select(void) {
    digitalWrite(pin_cs, LOW);
}

void sdcard_deselect(void) {
    digitalWrite(pin_cs, HIGH);
}