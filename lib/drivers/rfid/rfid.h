#ifndef RFID_H
#define RFID_H

#include <stdint.h>
#include <stdbool.h>
#include <SPI.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RFID_UID_SIZE 10

typedef struct {
    uint8_t uid[RFID_UID_SIZE];
    uint8_t size;
} CardUID_t;

bool rfid_init(uint8_t ss_pin, uint8_t rst_pin, SPIClass* spi);
bool rfid_is_card_present(void);
bool rfid_read_card(CardUID_t* card);
void rfid_halt(void);
void rfid_select(void);      // Pull CS low
void rfid_deselect(void);    // Pull CS high - RELEASES bus
void rfid_release_bus(void); // Ensure RFID releases SPI bus completely
void uid_to_string(const CardUID_t* card, char* buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif // RFID_H