#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void registration_init(void);
void registration_process(void);
void registration_cancel(void);

#ifdef __cplusplus
}
#endif

#endif // REGISTRATION_H