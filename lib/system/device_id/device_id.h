#ifndef DEVICE_ID_H
#define DEVICE_ID_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void device_id_init(void);
const char* device_id_get(void);
void device_id_generate(void);

#ifdef __cplusplus
}
#endif

#endif // DEVICE_ID_H