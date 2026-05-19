#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include "../config/server_config.h"
#include "lockfree_queue.h"

/* ─────────────────────────────────────────
   WORKER ROLES
   Each pool has a dedicated role — owns one queue
───────────────────────────────────────── */
typedef enum {
    WORKER_PARSE,
    WORKER_FORWARD,
    WORKER_STORE
} worker_role_t;

/* ─────────────────────────────────────────
   WORKER STATE
───────────────────────────────────────── */
typedef enum {
    WORKER_IDLE    = 0,
    WORKER_RUNNING = 1,
    WORKER_STOPPED = 2
} worker_state_t;

/* ─────────────────────────────────────────
   WORKER — one thread
───────────────────────────────────────── */
typedef struct {
    pthread_t       tid;
    worker_role_t   role;
    int             core_id;        /* CPU core pinned to */
    int             index;          /* worker index within pool */

    atomic_int      state;          /* worker_state_t */

    /* stats — read by watchdog */
    atomic_uint     jobs_processed;
    atomic_uint     jobs_failed;
    uint64_t        last_active_ns; /* timestamp of last job */
} worker_t;

/* ─────────────────────────────────────────
   THREAD POOL — one per role
───────────────────────────────────────── */
typedef struct {
    worker_t        workers[32];    /* max workers per pool */
    int             count;          /* actual worker count */
    worker_role_t   role;
    const char     *name;
    lockfree_queue_t *queue;        /* queue this pool drains */
    atomic_int      running;        /* 0 = shutdown signal */
} thread_pool_t;

/* ─────────────────────────────────────────
   GLOBAL POOLS
───────────────────────────────────────── */
extern thread_pool_t g_parse_pool;
extern thread_pool_t g_forward_pool;
extern thread_pool_t g_store_pool;

/* ─────────────────────────────────────────
   API
───────────────────────────────────────── */
int  thread_pool_init(thread_pool_t *pool,
                      worker_role_t  role,
                      const char    *name,
                      int            count,
                      int            core_start,
                      lockfree_queue_t *queue);

int  thread_pool_start(thread_pool_t *pool);
void thread_pool_stop(thread_pool_t *pool);
void thread_pool_join(thread_pool_t *pool);

/* init + start all three pools */
int  thread_pool_init_all(void);
void thread_pool_stop_all(void);
void thread_pool_join_all(void);

void thread_pool_print_stats(void);

#endif /* THREAD_POOL_H */