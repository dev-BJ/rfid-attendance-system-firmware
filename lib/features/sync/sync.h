#ifndef SYNC_H
#define SYNC_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void sync_init(void);
void sync_process(void);
bool sync_send_attendance(const char* card_id, const char* date, const char* time);
bool sync_register_card(const char* card_id, const char* device_id);
int sync_check_card(const char* card_id, const char* device_id);

#ifdef __cplusplus
}
#endif

#endif // SYNC_H