#ifndef CONVERTERS_H
#define CONVERTERS_H

#include <stdint.h>
#include "../config/packets.h"

typedef enum {
    CONVERT_OK         = 0,
    CONVERT_ERR_NULL   = 1,
    CONVERT_ERR_ENGINE = 2
} convert_result_t;

int convert_sequencer(const void *in, void *out);
int convert_imu(const void *in, void *out);
int convert_nav(const void *in, void *out);
int convert_control(const void *in, void *out);
int convert_guidance(const void *in, void *out);
int convert_gnss(const void *in, void *out);
int convert_fault(const void *in, void *out);
int convert_health(const void *in, void *out);
int convert_gimbal(const void *in, void *out);
int convert_ecfault(const void *in, void *out);
int convert_motor(const void *in, void *out);
int convert_spi(const void *in, void *out);
#endif /* CONVERTERS_H */

