#include <string.h>
#include <stdio.h>
#include "job_pool.h"

/* global pool instance — allocated in BSS, no heap */
job_pool_t g_job_pool;

/* ─────────────────────────────────────────
   INIT
───────────────────────────────────────── */
int job_pool_init(job_pool_t *pool)
{
    if (!pool) return -1;

    memset(pool, 0, sizeof(job_pool_t));

    /* push all jobs onto free stack */
    for (uint32_t i = 0; i < JOB_POOL_SIZE; i++) {
        pool->jobs[i].pool_index = i;
        atomic_store(&pool->jobs[i].state, JOB_FREE);
        atomic_store(&pool->free_stack[i], i);
    }
    
    atomic_store(&pool->stack_top, JOB_POOL_SIZE);
    atomic_store(&pool->in_use, 0);

    printf("[job_pool] initialised — %u slots, %zu bytes\n",
           JOB_POOL_SIZE,
           sizeof(job_pool_t));

    return 0;
}

/* ─────────────────────────────────────────
   ACQUIRE — lock-free pop from free stack
───────────────────────────────────────── */
packet_job_t *job_pool_acquire(job_pool_t *pool)
{
    uint32_t top, new_top, index;

    do {
        top = atomic_load_explicit(&pool->stack_top, memory_order_acquire);

        if (top == 0) {
            /* pool exhausted — critical, log and return NULL */
            fprintf(stderr, "[job_pool] EXHAUSTED — %u jobs in flight\n",
                    atomic_load(&pool->in_use));
            return NULL;
        }

        new_top = top - 1;
        index   = atomic_load_explicit(&pool->free_stack[new_top], memory_order_relaxed);

    } while (!atomic_compare_exchange_weak_explicit(
                &pool->stack_top,
                &top, new_top,
                memory_order_acq_rel,
                memory_order_acquire));

    packet_job_t *job = &pool->jobs[index];

    /* clear job before use — no stale data */
    memset(job->raw,       0, sizeof(job->raw));
    memset(job->converted, 0, sizeof(job->converted));
    job->data_len       = 0;
    job->cfg            = NULL;
    job->src_fd         = -1;
    job->dst_fd         = -1;
    job->recv_ns        = 0;
    job->parse_ns       = 0;
    job->forward_ns     = 0;
    job->seq            = 0;
    job->checksum_valid = 0;

    atomic_store_explicit(&job->state, JOB_RECVING, memory_order_release);
    atomic_fetch_add_explicit(&pool->in_use, 1, memory_order_relaxed);

    return job;
}

/* ─────────────────────────────────────────
   RELEASE — lock-free push back to free stack
───────────────────────────────────────── */
void job_pool_release(job_pool_t *pool, packet_job_t *job)
{
    if (!pool || !job) return;

    uint32_t index = job->pool_index;

    atomic_store_explicit(&job->state, JOB_FREE, memory_order_release);

    uint32_t top;
    do {
        top = atomic_load_explicit(&pool->stack_top, memory_order_acquire);
        atomic_store_explicit(&pool->free_stack[top], index, memory_order_relaxed);
    } while (!atomic_compare_exchange_weak_explicit(
                &pool->stack_top,
                &top, top + 1,
                memory_order_acq_rel,
                memory_order_acquire));

    atomic_fetch_sub_explicit(&pool->in_use, 1, memory_order_relaxed);
}

/* ─────────────────────────────────────────
   STATS
───────────────────────────────────────── */
uint32_t job_pool_in_use(job_pool_t *pool)
{
    return atomic_load_explicit(&pool->in_use, memory_order_relaxed);
}

uint32_t job_pool_free(job_pool_t *pool)
{
    return atomic_load_explicit(&pool->stack_top, memory_order_relaxed);
}