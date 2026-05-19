#ifndef EPOLL_SERVER_H
#define EPOLL_SERVER_H

#define _GNU_SOURCE
#include <stdint.h>
#include <stdatomic.h>
#include "../config/server_config.h"
#include "../config/pipe_config.h"

/* ─────────────────────────────────────────
   FD TYPE — what kind of fd triggered epoll
───────────────────────────────────────── */
typedef enum {
    FD_TYPE_LISTEN,     /* server listen socket — new connection incoming */
    FD_TYPE_CLIENT      /* connected client — data incoming */
} fd_type_t;

/* ─────────────────────────────────────────
   EPOLL CONTEXT — stored in epoll_event.data.ptr
   Tells the event loop what fd triggered and what pipe owns it
───────────────────────────────────────── */
typedef struct {
    fd_type_t       type;
    int             fd;
    pipe_config_t  *cfg;        /* which pipe this fd belongs to */
} epoll_ctx_t;

/* ─────────────────────────────────────────
   EPOLL SERVER
───────────────────────────────────────── */
typedef struct {
    int             epfd;                           /* epoll file descriptor */
    int             listen_fds[MAX_CONNECTIONS];    /* one per pipe */
    epoll_ctx_t     listen_ctxs[MAX_CONNECTIONS];   /* context per listen fd */
    int             pipe_count;

    atomic_int      running;
    pthread_t       tid;

    /* stats */
    atomic_uint     total_connections;
    atomic_uint     total_packets;
    atomic_uint     total_errors;
} epoll_server_t;

/* ─────────────────────────────────────────
   GLOBAL INSTANCE
───────────────────────────────────────── */
extern epoll_server_t g_epoll_server;

/* ─────────────────────────────────────────
   API
───────────────────────────────────────── */
int  epoll_server_init(epoll_server_t *srv);
int  epoll_server_start(epoll_server_t *srv);
void epoll_server_stop(epoll_server_t *srv);
void epoll_server_join(epoll_server_t *srv);
void epoll_server_print_stats(epoll_server_t *srv);

#endif /* EPOLL_SERVER_H */