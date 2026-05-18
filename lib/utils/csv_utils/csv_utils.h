#ifndef CSV_UTILS_H
#define CSV_UTILS_H

#include <stdint.h>
#include <stdbool.h>
#include <tuple>
#include <string>


#define FILE_REGISTERED_CARDS "/registered_cards.csv"
#define FILE_ATTENDANCE_LOG   "/attendance_log.csv"
#define FILE_PENDING_ATTENDANCE "/attendance_pending.csv"

void csv_utils_init_files(void);
void csv_utils_remove_files(void);
bool csv_utils_is_card_registered(const char* card_id);
bool csv_utils_register_card(const char* card_id, const char* parent_phone, const char* matric_no, const char* course_code);
bool csv_utils_append_attendance(const char* card_id, const char* date, 
                                  const char* time, const char* device_id);
bool csv_utils_check_attendance_today(const char* card_id, const char* date);
std::tuple<std::string, std::string, std::string> csv_utils_fetch_id_data(const char* card_id);



#endif // CSV_UTILS_H
