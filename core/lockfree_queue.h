#ifndef LOCKFREE_QUEUE_H
#define LOCKFREE_QUEUE_H

#include <stdint.h>
#include <stdatomic.h>
#include <stdalign.h>
#include "../config/server_config.h"
#include "job_pool.h"

/* ─────────────────────────────────────────
   DESIGN
   MPMC lock-free ring buffer
   Dmitry Vyukov's sequence-based algorithm
   Power-of-2 capacity enforced by server_config.h assertions
   Cache-line aligned head/tail prevents false sharing
───────────────────────────────────────── */

#define CACHE_LINE_SIZE  64
#define MAX_QUEUE_SIZE   8192   /* largest of all queue sizes */

/* ─────────────────────────────────────────
   SLOT
───────────────────────────────────────── */
typedef struct {
    atomic_uint     sequence;
    packet_job_t   *job;
} queue_slot_t;

/* ─────────────────────────────────────────
   QUEUE — single type for all three queues
───────────────────────────────────────── */
typedef struct {
    alignas(CACHE_LINE_SIZE) atomic_uint  head;
    alignas(CACHE_LINE_SIZE) atomic_uint  tail;

    queue_slot_t  slots[MAX_QUEUE_SIZE];
    uint32_t      capacity;   /* actual capacity used by this instance */
    uint32_t      mask;       /* capacity - 1 for fast modulo */
    const char   *name;

    /* stats — read by watchdog */
    atomic_uint   total_pushed;
    atomic_uint   total_popped;
    atomic_uint   total_dropped;
} lockfree_queue_t;

/* ─────────────────────────────────────────
   API
───────────────────────────────────────── */
void          queue_init(lockfree_queue_t *q, uint32_t capacity, const char *name);
int           queue_push(lockfree_queue_t *q, packet_job_t *job);   /* 1=ok 0=full */
packet_job_t *queue_pop (lockfree_queue_t *q);                      /* NULL=empty */
uint32_t      queue_depth(lockfree_queue_t *q);
uint32_t      queue_depth_pct(lockfree_queue_t *q);

/* ─────────────────────────────────────────
   GLOBAL INSTANCES
───────────────────────────────────────── */
extern lockfree_queue_t g_parse_queue;
extern lockfree_queue_t g_forward_queue;
extern lockfree_queue_t g_store_queue;

void queue_init_all(void);
void queue_print_stats(void);

#endif /* LOCKFREE_QUEUE_H */