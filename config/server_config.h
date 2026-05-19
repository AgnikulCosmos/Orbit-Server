#ifndef SERVER_CONFIG_H
#define SERVER_CONFIG_H

#include <stdint.h>
#include <stddef.h>

/* ─────────────────────────────────────────
   NETWORK
───────────────────────────────────────── */
#define MAX_CONNECTIONS         512
#define MAX_PACKET_SIZE         1024        /* bytes — future proof */
#define TCP_BACKLOG             16
#define RECV_TIMEOUT_MS         5000        /* ms before session dropped */

/* ─────────────────────────────────────────
   MEMORY POOL
───────────────────────────────────────── */
#define JOB_POOL_SIZE           8192        /* pre-allocated jobs */
#define SESSION_POOL_SIZE       MAX_CONNECTIONS

/* ─────────────────────────────────────────
   QUEUES
───────────────────────────────────────── */
#define PARSE_QUEUE_SIZE        4096        /* epoll → parse workers */
#define FORWARD_QUEUE_SIZE      4096        /* parse → forward workers */
#define STORE_QUEUE_SIZE        8192        /* parse → store writers — deeper, cold path */

/* ─────────────────────────────────────────
   THREAD POOL
───────────────────────────────────────── */
#define PARSE_WORKER_COUNT      8
#define FORWARD_WORKER_COUNT    4
#define STORE_WORKER_COUNT      2

/* CPU core pinning — adjust to your server topology */
#define EPOLL_CORE              0
#define PARSE_CORE_START        1           /* cores 1-8  */
#define FORWARD_CORE_START      9           /* cores 9-12 */
#define STORE_CORE_START        13          /* cores 13-14 */
#define WATCHDOG_CORE           15

/* ─────────────────────────────────────────
   SCHEDULING
───────────────────────────────────────── */
#define EPOLL_SCHED_PRIORITY    99
#define PARSE_SCHED_PRIORITY    90
#define FORWARD_SCHED_PRIORITY  80
#define STORE_SCHED_PRIORITY    0           /* SCHED_NORMAL */

/* ─────────────────────────────────────────
   STORAGE
───────────────────────────────────────── */
#define BINLOG_DIR              "./logs"
#define BINLOG_MAX_SIZE_MB      1024        /* rotate after 1GB */

/* ─────────────────────────────────────────
   WATCHDOG
───────────────────────────────────────── */
#define WATCHDOG_INTERVAL_MS    1000        /* health check interval */
#define WATCHDOG_PACKET_TIMEOUT_MS 2000    /* alert if no packet for this long */
#define WATCHDOG_QUEUE_WARN     75          /* % queue full before warning */

/* ─────────────────────────────────────────
   EPOLL
───────────────────────────────────────── */
#define EPOLL_MAX_EVENTS        256
#define EPOLL_TIMEOUT_MS        1000

/* ─────────────────────────────────────────
   LOGGING
───────────────────────────────────────── */
typedef enum {
    LOG_DEBUG   = 0,
    LOG_INFO    = 1,
    LOG_WARN    = 2,
    LOG_ERROR   = 3,
    LOG_FATAL   = 4
} log_level_t;

#define LOG_LEVEL               LOG_DEBUG   /* change per environment */

/* ─────────────────────────────────────────
   COMPILE-TIME ASSERTIONS
───────────────────────────────────────── */
_Static_assert((JOB_POOL_SIZE   & (JOB_POOL_SIZE   - 1)) == 0, "JOB_POOL_SIZE must be power of 2");
_Static_assert((PARSE_QUEUE_SIZE  & (PARSE_QUEUE_SIZE  - 1)) == 0, "PARSE_QUEUE_SIZE must be power of 2");
_Static_assert((FORWARD_QUEUE_SIZE & (FORWARD_QUEUE_SIZE - 1)) == 0, "FORWARD_QUEUE_SIZE must be power of 2");
_Static_assert((STORE_QUEUE_SIZE  & (STORE_QUEUE_SIZE  - 1)) == 0, "STORE_QUEUE_SIZE must be power of 2");

#endif /* SERVER_CONFIG_H */