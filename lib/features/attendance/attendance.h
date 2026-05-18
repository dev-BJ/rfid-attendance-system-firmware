#ifndef ATTENDANCE_H
#define ATTENDANCE_H

#include <stdint.h>
#include <stdbool.h>
// #include <utility>
#include <string>

extern bool card_being_processed;

void attendance_init(void);
void attendance_process(void);
bool attendance_record(const char* card_id);
bool attendance_check_duplicate(const char* card_id);
bool attendance_is_registered(const char *card_id);


#endif // ATTENDANCE_H