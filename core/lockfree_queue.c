#include <stdio.h>
#include <string.h>
#include "lockfree_queue.h"

/* ─────────────────────────────────────────
   GLOBAL INSTANCES — BSS, no heap
───────────────────────────────────────── */
lockfree_queue_t g_parse_queue;
lockfree_queue_t g_forward_queue;
lockfree_queue_t g_store_queue;

/* ─────────────────────────────────────────
   INIT
───────────────────────────────────────── */
void queue_init(lockfree_queue_t *q, uint32_t capacity, const char *name)
{
    memset(q, 0, sizeof(*q));

    q->capacity = capacity;
    q->mask     = capacity - 1;
    q->name     = name;

    atomic_store(&q->head,          0);
    atomic_store(&q->tail,          0);
    atomic_store(&q->total_pushed,  0);
    atomic_store(&q->total_popped,  0);
    atomic_store(&q->total_dropped, 0);

    for (uint32_t i = 0; i < capacity; i++)
        atomic_store(&q->slots[i].sequence, i);

    printf("[queue] %-16s capacity=%u\n", name, capacity);
}

/* ─────────────────────────────────────────
   PUSH — MPMC lock-free
   Returns 1 on success, 0 if full
───────────────────────────────────────── */
int queue_push(lockfree_queue_t *q, packet_job_t *job)
{
    uint32_t pos = atomic_load_explicit(&q->head, memory_order_relaxed);

    for (;;) {
        queue_slot_t *slot = &q->slots[pos & q->mask];
        uint32_t seq = atomic_load_explicit(&slot->sequence, memory_order_acquire);
        int32_t  diff = (int32_t)seq - (int32_t)pos;

        if (diff == 0) {
            /* slot is free — try to claim it */
            if (atomic_compare_exchange_weak_explicit(
                    &q->head, &pos, pos + 1,
                    memory_order_relaxed, memory_order_relaxed)) {
                slot->job = job;
                atomic_store_explicit(&slot->sequence, pos + 1, memory_order_release);
                atomic_fetch_add_explicit(&q->total_pushed, 1, memory_order_relaxed);
                return 1;
            }
        } else if (diff < 0) {
            /* queue full */
            atomic_fetch_add_explicit(&q->total_dropped, 1, memory_order_relaxed);
            return 0;
        } else {
            /* another producer moved head — reload */
            pos = atomic_load_explicit(&q->head, memory_order_relaxed);
        }
    }
}

/* ─────────────────────────────────────────
   POP — MPMC lock-free
   Returns job or NULL if empty
───────────────────────────────────────── */
packet_job_t *queue_pop(lockfree_queue_t *q)
{
    uint32_t pos = atomic_load_explicit(&q->tail, memory_order_relaxed);

    for (;;) {
        queue_slot_t *slot = &q->slots[pos & q->mask];
        uint32_t seq = atomic_load_explicit(&slot->sequence, memory_order_acquire);
        int32_t  diff = (int32_t)seq - (int32_t)(pos + 1);

        if (diff == 0) {
            /* slot has data — try to claim it */
            if (atomic_compare_exchange_weak_explicit(
                    &q->tail, &pos, pos + 1,
                    memory_order_relaxed, memory_order_relaxed)) {
                packet_job_t *job = slot->job;
                atomic_store_explicit(&slot->sequence,
                    pos + q->capacity + 1,
                    memory_order_release);
                atomic_fetch_add_explicit(&q->total_popped, 1, memory_order_relaxed);
                return job;
            }
        } else if (diff < 0) {
            /* queue empty */
            return NULL;
        } else {
            /* another consumer moved tail — reload */
            pos = atomic_load_explicit(&q->tail, memory_order_relaxed);
        }
    }
}

/* ─────────────────────────────────────────
   STATS
───────────────────────────────────────── */
uint32_t queue_depth(lockfree_queue_t *q)
{
    uint32_t h = atomic_load_explicit(&q->head, memory_order_relaxed);
    uint32_t t = atomic_load_explicit(&q->tail, memory_order_relaxed);
    return h - t;
}

uint32_t queue_depth_pct(lockfree_queue_t *q)
{
    return (queue_depth(q) * 100) / q->capacity;
}

/* ─────────────────────────────────────────
   INIT ALL
───────────────────────────────────────── */
void queue_init_all(void)
{
    queue_init(&g_parse_queue,   PARSE_QUEUE_SIZE,   "parse_queue");
    queue_init(&g_forward_queue, FORWARD_QUEUE_SIZE, "forward_queue");
    queue_init(&g_store_queue,   STORE_QUEUE_SIZE,   "store_queue");
}

/* ─────────────────────────────────────────
   PRINT STATS — called by watchdog
───────────────────────────────────────── */
void queue_print_stats(void)
{
    lockfree_queue_t *qs[] = { &g_parse_queue, &g_forward_queue, &g_store_queue };

    for (int i = 0; i < 3; i++) {
        lockfree_queue_t *q = qs[i];
        printf("[queue] %-16s depth=%4u (%3u%%) pushed=%u popped=%u dropped=%u\n",
               q->name,
               queue_depth(q),
               queue_depth_pct(q),
               atomic_load(&q->total_pushed),
               atomic_load(&q->total_popped),
               atomic_load(&q->total_dropped));
    }
}