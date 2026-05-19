#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sched.h>
#include <errno.h>
#include "thread_pool.h"
#include "job_pool.h"

/* ─────────────────────────────────────────
   FORWARD DECLARATIONS — pipeline handlers
   Defined in pipeline.c — linked in later
───────────────────────────────────────── */
extern void pipeline_handle_parse(packet_job_t *job);
extern void pipeline_handle_forward(packet_job_t *job);
extern void pipeline_handle_store(packet_job_t *job);

/* ─────────────────────────────────────────
   GLOBAL POOLS
───────────────────────────────────────── */
thread_pool_t g_parse_pool;
thread_pool_t g_forward_pool;
thread_pool_t g_store_pool;

/* ─────────────────────────────────────────
   HELPERS
───────────────────────────────────────── */
static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

static int pin_thread_to_core(int core_id)
{
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);

    int rc = pthread_setaffinity_np(pthread_self(), sizeof(cpuset), &cpuset);
    if (rc != 0) {
        fprintf(stderr, "[thread_pool] WARNING: pin to core %d failed: %s\n",
                core_id, strerror(rc));
        return -1;
    }
    return 0;
}

static int set_realtime_priority(int priority)
{
    if (priority <= 0) return 0;  /* SCHED_NORMAL */

    struct sched_param param = { .sched_priority = priority };
    int rc = pthread_setschedparam(pthread_self(), SCHED_FIFO, &param);
    if (rc != 0) {
        /* non-fatal — continue without RT priority */
        fprintf(stderr, "[thread_pool] WARNING: RT priority %d failed: %s"
                        " (run as root for RT scheduling)\n",
                priority, strerror(rc));
        return -1;
    }
    return 0;
}

/* ─────────────────────────────────────────
   DISPATCH — route job to correct handler
───────────────────────────────────────── */
static void dispatch(worker_t *w, packet_job_t *job)
{
    switch (w->role) {
        case WORKER_PARSE:
            pipeline_handle_parse(job);
            break;
        case WORKER_FORWARD:
            pipeline_handle_forward(job);
            break;
        case WORKER_STORE:
            pipeline_handle_store(job);
            break;
    }
}

/* ─────────────────────────────────────────
   WORKER THREAD ENTRY
───────────────────────────────────────── */
static void *worker_thread(void *arg)
{
    worker_t     *w    = (worker_t*)arg;
    thread_pool_t *pool = NULL;

    /* find parent pool from role */
    switch (w->role) {
        case WORKER_PARSE:   pool = &g_parse_pool;   break;
        case WORKER_FORWARD: pool = &g_forward_pool; break;
        case WORKER_STORE:   pool = &g_store_pool;   break;
    }

    /* pin to CPU core */
    pin_thread_to_core(w->core_id);

    /* set scheduling priority */
    int priority = 0;
    switch (w->role) {
        case WORKER_PARSE:   priority = PARSE_SCHED_PRIORITY;   break;
        case WORKER_FORWARD: priority = FORWARD_SCHED_PRIORITY; break;
        case WORKER_STORE:   priority = STORE_SCHED_PRIORITY;   break;
    }
    set_realtime_priority(priority);

    printf("[thread_pool] %s worker[%d] started on core %d\n",
           pool->name, w->index, w->core_id);

    atomic_store(&w->state, WORKER_RUNNING);

    /* ── hot loop ── */
    while (atomic_load_explicit(&pool->running, memory_order_relaxed)) {

        packet_job_t *job = queue_pop(pool->queue);

        if (job == NULL) {
            /* queue empty — yield briefly, avoid busy spin burning CPU */
            struct timespec ts = { .tv_sec = 0, .tv_nsec = 100 };
            nanosleep(&ts, NULL);
            continue;
        }

        w->last_active_ns = now_ns();

        dispatch(w, job);

        atomic_fetch_add_explicit(&w->jobs_processed, 1, memory_order_relaxed);
    }

    atomic_store(&w->state, WORKER_STOPPED);

    printf("[thread_pool] %s worker[%d] stopped — processed=%u failed=%u\n",
           pool->name, w->index,
           atomic_load(&w->jobs_processed),
           atomic_load(&w->jobs_failed));

    return NULL;
}

/* ─────────────────────────────────────────
   INIT
───────────────────────────────────────── */
int thread_pool_init(thread_pool_t *pool,
                     worker_role_t  role,
                     const char    *name,
                     int            count,
                     int            core_start,
                     lockfree_queue_t *queue)
{
    if (!pool || !name || !queue || count <= 0 || count > 32)
        return -1;

    memset(pool, 0, sizeof(*pool));

    pool->role  = role;
    pool->name  = name;
    pool->count = count;
    pool->queue = queue;
    atomic_store(&pool->running, 1);

    for (int i = 0; i < count; i++) {
        worker_t *w = &pool->workers[i];
        w->role    = role;
        w->index   = i;
        w->core_id = core_start + i;
        atomic_store(&w->state,          WORKER_IDLE);
        atomic_store(&w->jobs_processed, 0);
        atomic_store(&w->jobs_failed,    0);
        w->last_active_ns = 0;
    }

    printf("[thread_pool] %-16s initialised — %d workers cores=%d-%d\n",
           name, count, core_start, core_start + count - 1);

    return 0;
}

/* ─────────────────────────────────────────
   START — spawn all workers
───────────────────────────────────────── */
int thread_pool_start(thread_pool_t *pool)
{
    if (!pool) return -1;

    for (int i = 0; i < pool->count; i++) {
        int rc = pthread_create(&pool->workers[i].tid, NULL,
                                worker_thread, &pool->workers[i]);
        if (rc != 0) {
            fprintf(stderr, "[thread_pool] %s worker[%d] create failed: %s\n",
                    pool->name, i, strerror(rc));
            return -1;
        }
    }
    return 0;
}

/* ─────────────────────────────────────────
   STOP — signal workers to exit
───────────────────────────────────────── */
void thread_pool_stop(thread_pool_t *pool)
{
    if (!pool) return;
    atomic_store(&pool->running, 0);
    printf("[thread_pool] %s stop signalled\n", pool->name);
}

/* ─────────────────────────────────────────
   JOIN — wait for all workers to exit
───────────────────────────────────────── */
void thread_pool_join(thread_pool_t *pool)
{
    if (!pool) return;

    for (int i = 0; i < pool->count; i++)
        pthread_join(pool->workers[i].tid, NULL);

    printf("[thread_pool] %s all workers joined\n", pool->name);
}

/* ─────────────────────────────────────────
   INIT ALL THREE POOLS
───────────────────────────────────────── */
int thread_pool_init_all(void)
{
    int rc = 0;

    rc |= thread_pool_init(&g_parse_pool,
                           WORKER_PARSE,   "parse_pool",
                           PARSE_WORKER_COUNT,
                           PARSE_CORE_START,
                           &g_parse_queue);

    rc |= thread_pool_init(&g_forward_pool,
                           WORKER_FORWARD, "forward_pool",
                           FORWARD_WORKER_COUNT,
                           FORWARD_CORE_START,
                           &g_forward_queue);

    rc |= thread_pool_init(&g_store_pool,
                           WORKER_STORE,   "store_pool",
                           STORE_WORKER_COUNT,
                           STORE_CORE_START,
                           &g_store_queue);

    return rc;
}

void thread_pool_stop_all(void)
{
    thread_pool_stop(&g_parse_pool);
    thread_pool_stop(&g_forward_pool);
    thread_pool_stop(&g_store_pool);
}

void thread_pool_join_all(void)
{
    thread_pool_join(&g_parse_pool);
    thread_pool_join(&g_forward_pool);
    thread_pool_join(&g_store_pool);
}

/* ─────────────────────────────────────────
   STATS — called by watchdog
───────────────────────────────────────── */
void thread_pool_print_stats(void)
{
    thread_pool_t *pools[] = { &g_parse_pool, &g_forward_pool, &g_store_pool };

    for (int p = 0; p < 3; p++) {
        thread_pool_t *pool = pools[p];
        uint32_t total = 0, failed = 0;

        for (int i = 0; i < pool->count; i++) {
            total  += atomic_load(&pool->workers[i].jobs_processed);
            failed += atomic_load(&pool->workers[i].jobs_failed);
        }

        printf("[thread_pool] %-16s workers=%d total_jobs=%u failed=%u\n",
               pool->name, pool->count, total, failed);
    }
}