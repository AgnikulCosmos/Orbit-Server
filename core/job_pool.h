#ifndef JOB_POOL_H
#define JOB_POOL_H

#include <stdint.h>
#include <stdatomic.h>
#include "../config/server_config.h"

/* ─────────────────────────────────────────
   FORWARD DECLARATIONS
───────────────────────────────────────── */
typedef struct pipe_config pipe_config_t;

/* ─────────────────────────────────────────
   JOB STATES
───────────────────────────────────────── */
typedef enum {
    JOB_FREE        = 0,
    JOB_RECVING     = 1,
    JOB_PARSING     = 2,
    JOB_CONVERTING  = 3,
    JOB_FORWARDING  = 4,
    JOB_STORING     = 5,
    JOB_DONE        = 6
} job_state_t;

/* ─────────────────────────────────────────
   PACKET JOB — unit of work through pipeline
───────────────────────────────────────── */
typedef struct {
    /* state */
    atomic_int      state;                      /* job_state_t — atomic for lock-free tracking */

    /* packet data */
    uint8_t         raw[MAX_PACKET_SIZE];       /* received bytes */
    uint8_t         converted[MAX_PACKET_SIZE]; /* after conversion */
    size_t          data_len;                   /* actual packet size */

    /* routing */
    pipe_config_t  *cfg;                        /* which pipe this job belongs to */
    int             src_fd;                     /* inbound socket fd */
    int             dst_fd;                     /* outbound forward fd */

    /* timing — for latency tracking */
    uint64_t        recv_ns;                    /* arrival timestamp */
    uint64_t        parse_ns;                   /* parse complete timestamp */
    uint64_t        forward_ns;                 /* forward complete timestamp */

    /* integrity */
    uint32_t        seq;                        /* sequence number */
    uint8_t         checksum_valid;             /* 1 = passed, 0 = failed */

    /* pool internals */
    uint32_t        pool_index;                 /* index in pool — for O(1) return */
} packet_job_t;

/* ─────────────────────────────────────────
   POOL
───────────────────────────────────────── */
typedef struct {
    packet_job_t    jobs[JOB_POOL_SIZE];        /* pre-allocated — never malloc'd */
    atomic_uint     free_stack[JOB_POOL_SIZE];  /* lock-free free list */
    atomic_uint     stack_top;                  /* top of free stack */
    atomic_uint     in_use;                     /* current jobs in flight */
} job_pool_t;

/* ─────────────────────────────────────────
   API
───────────────────────────────────────── */

/* initialise pool — call once at startup before any threads start */
int  job_pool_init(job_pool_t *pool);

/* acquire a free job — returns NULL if pool exhausted */
packet_job_t *job_pool_acquire(job_pool_t *pool);

/* return job back to pool — must be called after pipeline complete */
void job_pool_release(job_pool_t *pool, packet_job_t *job);

/* stats */
uint32_t job_pool_in_use(job_pool_t *pool);
uint32_t job_pool_free(job_pool_t *pool);

/* global pool instance */
extern job_pool_t g_job_pool;

#endif /* JOB_POOL_H */