#include "rfid.h"
#include <MFRC522.h>
#include <SPI.h>

static MFRC522* mfrc522 = NULL;
static uint8_t pin_ss;
static SPIClass* spi_bus;

bool rfid_init(uint8_t ss_pin, uint8_t rst_pin, SPIClass* spi) {
    pin_ss = ss_pin;
    spi_bus = spi;

    rfid_select();  // Sselect initially
    
    mfrc522 = new MFRC522(ss_pin, rst_pin);
    // Initialize with correct pins - library will use SPI bus
    mfrc522->PCD_Init();
    
    // Verify connection
    byte v = mfrc522->PCD_ReadRegister(MFRC522::VersionReg);
    if (v == 0x00 || v == 0xFF) {
        rfid_deselect();
        return false;
    }
    
    rfid_deselect();
    return true;
}

bool rfid_is_card_present(void) {
    if (mfrc522 == NULL) return false;
    
    rfid_select();  // Select before checking for card
    // Look for new cards
    if (!mfrc522->PICC_IsNewCardPresent()) {
        rfid_deselect();
        return false;
    }
    
    // Select one of the cards
    if (!mfrc522->PICC_ReadCardSerial()) {
        rfid_deselect();
        return false;
    }
    
    rfid_deselect();
    return true;
}

bool rfid_read_card(CardUID_t* card) {
    if (mfrc522 == NULL || card == NULL) return false;
    rfid_select();  // Select before reading card
    
    card->size = 0;

    card->size = mfrc522->uid.size;
    if (card->size > RFID_UID_SIZE) {
        card->size = RFID_UID_SIZE;
    }
    
    memcpy(card->uid, mfrc522->uid.uidByte, card->size);
    rfid_deselect();
    
    return true;
}

void rfid_halt(void) {
    if (mfrc522 == NULL) return;
    
    rfid_select();  // Select before halting
    mfrc522->PICC_HaltA();
    mfrc522->PCD_StopCrypto1();
    rfid_deselect();
}

void rfid_select(void) {
    digitalWrite(pin_ss, LOW);
}

void rfid_deselect(void) {
    digitalWrite(pin_ss, HIGH);
}

void uid_to_string(const CardUID_t* card, char* buffer, size_t buffer_size) {
    if (card == NULL || buffer == NULL || buffer_size == 0) return;
    
    buffer[0] = '\0';
    size_t pos = 0;
    
    for (uint8_t i = 0; i < card->size && pos < buffer_size - 3; i++) {
        snprintf(buffer + pos, buffer_size - pos, "%02X", card->uid[i]);
        pos += 2;
    }
    
    buffer[pos] = '\0';
}