#ifndef PIPE_CONFIG_H
#define PIPE_CONFIG_H

//#ifndef TDMS_TEST_MODE

#include <stdint.h>
#include <stddef.h>
#include "../core/job_pool.h"


/* ─────────────────────────────────────────
   FUNCTION POINTER TYPES
───────────────────────────────────────── */
typedef int (*parser_fn_t)   (const void *raw, void *out, size_t len);
typedef int (*converter_fn_t)(const void *in, void *out);
typedef void (*store_fn_t)    (packet_job_t *job);
typedef void (*forward_fn_t)  (packet_job_t *job);
typedef void (*writer_fn_t)(packet_job_t *job);
/* ─────────────────────────────────────────
   PIPE CONFIG — one entry per TCP port
───────────────────────────────────────── */
typedef struct pipe_config {
    const char      *name;
    uint16_t         src_port;      /* inbound TCP port */
    uint16_t         dst_port;      /* outbound forward port */
    const char      *dst_ip;        /* forward destination IP */
    size_t           packet_size;   /* expected bytes per packet */

    parser_fn_t      parser;
    converter_fn_t   converter;
    store_fn_t       store;         /* NULL = skip storage */
    forward_fn_t     forward; 
    writer_fn_t      writer;      /* NULL = skip forward */
} pipe_config_t;

/* ─────────────────────────────────────────
   GLOBAL CONFIG TABLE
───────────────────────────────────────── */
extern pipe_config_t g_pipes[];
extern int           g_pipe_count;

#endif /* PIPE_CONFIG_H */