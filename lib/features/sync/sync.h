#ifndef SYNC_H
#define SYNC_H

#include <stdint.h>
#include <stdbool.h>
#include <tuple> // Required for std::pair
#include <string>

void sync_init(void);
void sync_process(void);
bool sync_send_attendance(const char* card_id, const char* date, const char* time);
bool sync_register_card(const char* card_id, const char* device_id);
std::tuple<int, std::string, std::string, std::string> sync_check_card(const char* card_id, const char* device_id);
int sync_verify_card(const char* card_id, const char* device_id);
void sync_send_sms(const std::string& number, const std::string& message);

#endif // SYNC_H