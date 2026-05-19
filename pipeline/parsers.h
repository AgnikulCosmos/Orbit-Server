// #ifndef PARSERS_H
// #define PARSERS_H

// #include <stdint.h>
// #include <stddef.h>
// #include "../config/packets.h"

// typedef enum {
//     PARSE_OK           = 0,
//     PARSE_ERR_SIZE     = 1,
//     PARSE_ERR_CHECKSUM = 2,
//     PARSE_ERR_ENGINE   = 3,
//     PARSE_ERR_NULL     = 4
// } parse_result_t;

// parse_result_t parse_sequencer(const void *raw, void *out, size_t len);
// parse_result_t parse_imu(const void *raw, void *out, size_t len);

// #endif /* PARSERS_H */


#ifndef PARSERS_H
#define PARSERS_H

#include <stddef.h>
#include <stdint.h>
#include "../config/packets.h"

/* Keep your enum for internal logic use */
typedef enum {
    PARSE_OK       = 0,
    PARSE_ERR_NULL = -1,
    PARSE_ERR_SIZE = -2
} parse_result_t;

/* CHANGE THESE to match the wrapper signatures exactly */
int parse_sequencer(const void *raw, void *out, size_t len);
int parse_imu(const void *raw, void *out, size_t len);
int parse_nav(const void *raw, void *out, size_t len);
int parse_control(const void *raw, void *out, size_t len);
int parse_guidance(const void *raw, void *out, size_t len);
int parse_gnss(const void *raw, void *out, size_t len);
int parse_fault(const void *raw, void *out, size_t len);
int parse_health(const void *raw, void *out, size_t len);
int parse_gimbal(const void *raw, void *out, size_t len);
int parse_ecfault(const void *raw, void *out, size_t len);
int parse_motor(const void *raw, void *out, size_t len);
int parse_spi(const void *raw, void *out, size_t len);
#endif