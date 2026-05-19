#ifndef SESSION_H
#define SESSION_H

#include <stdint.h>
#include "../config/pipe_config.h"
#include "../config/server_config.h"

/* ─────────────────────────────────────────
   EMBEDDED EPOLL CTX
   Mirrors epoll_ctx_t fields exactly — avoids
   circular include with epoll_server.h
   Cast to epoll_ctx_t* at call site in epoll_server.c
───────────────────────────────────────── */
typedef struct {
    int            type;    /* FD_TYPE_LISTEN or FD_TYPE_CLIENT */
    int            fd;
    pipe_config_t *cfg;
} session_epoll_ctx_t;

/* ─────────────────────────────────────────
   SESSION
───────────────────────────────────────── */
typedef struct {
    int                  fd;
    int                  dst_fd;
    pipe_config_t       *cfg;

    uint8_t              buf[MAX_PACKET_SIZE];
    size_t               buf_len;

    uint64_t             last_active_ns;
    uint32_t             packets_recv;
    uint32_t             packets_dropped;
    char                 peer_ip[16];

    session_epoll_ctx_t  epoll_ctx;     /* embedded — pointer stored in epoll event */
} session_t;

/* ─────────────────────────────────────────
   TABLE
───────────────────────────────────────── */
#define SESSION_TABLE_SIZE  1024
#define SESSION_TABLE_MASK  (SESSION_TABLE_SIZE - 1)

_Static_assert((SESSION_TABLE_SIZE & (SESSION_TABLE_SIZE-1)) == 0,
               "SESSION_TABLE_SIZE must be power of 2");

/* ─────────────────────────────────────────
   API
───────────────────────────────────────── */
void       session_table_init(void);
session_t *session_alloc(int fd, pipe_config_t *cfg, const char *peer_ip);
session_t *session_find(int fd);
void       session_free(session_t *s);
int        session_check_timeouts(uint64_t timeout_ns);
uint32_t   session_active_count(void);
void       session_print_stats(void);

#endif