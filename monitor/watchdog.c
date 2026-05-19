#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sched.h>
#include <pthread.h>
#include <stdatomic.h>
#include "watchdog.h"
#include "../core/job_pool.h"
#include "../core/lockfree_queue.h"
#include "../core/thread_pool.h"
#include "../core/epoll_server.h"
#include "../pipeline/pipeline.h"
#include "../storage/store.h"
#include "../config/server_config.h"

watchdog_status_t g_watchdog_status = {0};

static pthread_t    wd_tid;
static atomic_int   wd_running = 1;

static const char *health_str(health_t h)
{
    switch (h) {
        case HEALTH_OK:       return "OK      ";
        case HEALTH_WARN:     return "WARN    ";
        case HEALTH_CRITICAL: return "CRITICAL";
        default:              return "UNKNOWN ";
    }
}

/* ── check queue depth → health ── */
static health_t check_queue(lockfree_queue_t *q)
{
    uint32_t pct = queue_depth_pct(q);
    if (pct >= 90) return HEALTH_CRITICAL;
    if (pct >= WATCHDOG_QUEUE_WARN) return HEALTH_WARN;
    return HEALTH_OK;
}

/* ── check job pool ── */
static health_t check_pool(void)
{
    uint32_t used = job_pool_in_use(&g_job_pool);
    uint32_t pct  = (used * 100) / JOB_POOL_SIZE;
    if (pct >= 90) return HEALTH_CRITICAL;
    if (pct >= 75) return HEALTH_WARN;
    return HEALTH_OK;
}

/* ── check workers — any stopped unexpectedly ── */
static health_t check_workers(void)
{
    thread_pool_t *pools[] = {
        &g_parse_pool, &g_forward_pool, &g_store_pool
    };

    for (int p = 0; p < 3; p++) {
        for (int i = 0; i < pools[p]->count; i++) {
            worker_state_t s = atomic_load(&pools[p]->workers[i].state);
            if (s == WORKER_STOPPED) return HEALTH_CRITICAL;
        }
    }
    return HEALTH_OK;
}

/* ── check packet rate — stale if no packets in timeout window ── */
static health_t check_packet_rate(uint32_t prev, uint32_t curr)
{
    if (curr == prev) return HEALTH_WARN;   /* no packets this interval */
    return HEALTH_OK;
}

/* ── aggregate to overall ── */
static health_t aggregate(watchdog_status_t *s)
{
    if (s->parse_queue   == HEALTH_CRITICAL ||
        s->forward_queue == HEALTH_CRITICAL ||
        s->store_queue   == HEALTH_CRITICAL ||
        s->job_pool      == HEALTH_CRITICAL ||
        s->workers       == HEALTH_CRITICAL)
        return HEALTH_CRITICAL;

    if (s->parse_queue   == HEALTH_WARN ||
        s->forward_queue == HEALTH_WARN ||
        s->store_queue   == HEALTH_WARN ||
        s->job_pool      == HEALTH_WARN)
        return HEALTH_WARN;

    return HEALTH_OK;
}

void watchdog_print(void)
{
    watchdog_status_t *s = &g_watchdog_status;

    printf("\n[watchdog] ─────────────────────────────────\n");
    printf("[watchdog] overall        : %s\n", health_str(s->overall));
    printf("[watchdog] parse_queue    : %s depth=%u%%\n",
           health_str(s->parse_queue),   queue_depth_pct(&g_parse_queue));
    printf("[watchdog] forward_queue  : %s depth=%u%%\n",
           health_str(s->forward_queue), queue_depth_pct(&g_forward_queue));
    printf("[watchdog] store_queue    : %s depth=%u%%\n",
           health_str(s->store_queue),   queue_depth_pct(&g_store_queue));
    printf("[watchdog] job_pool       : %s in_use=%u/%u\n",
           health_str(s->job_pool),
           job_pool_in_use(&g_job_pool), JOB_POOL_SIZE);
    printf("[watchdog] workers        : %s\n", health_str(s->workers));
    printf("[watchdog] dropped_total  : %u\n", s->dropped_total);

    pipeline_print_stats();
    epoll_server_print_stats(&g_epoll_server);
    store_print_stats();
    printf("[watchdog] ─────────────────────────────────\n\n");
}

static void *watchdog_thread(void *arg)
{
    (void)arg;

    /* pin to watchdog core — lowest priority, non-RT */
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(WATCHDOG_CORE, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpuset), &cpuset);

    printf("[watchdog] started on core %d interval=%dms\n",
           WATCHDOG_CORE, WATCHDOG_INTERVAL_MS);

    uint32_t prev_packets = 0;

    while (atomic_load_explicit(&wd_running, memory_order_relaxed)) {

        struct timespec ts = {
            .tv_sec  =  WATCHDOG_INTERVAL_MS / 1000,
            .tv_nsec = (WATCHDOG_INTERVAL_MS % 1000) * 1000000L
        };
        nanosleep(&ts, NULL);

        watchdog_status_t *s = &g_watchdog_status;

        /* ── gather health ── */
        s->parse_queue   = check_queue(&g_parse_queue);
        s->forward_queue = check_queue(&g_forward_queue);
        s->store_queue   = check_queue(&g_store_queue);
        s->job_pool      = check_pool();
        s->workers       = check_workers();

        uint32_t curr_packets = atomic_load(&g_epoll_server.total_packets);
        s->dropped_total      = atomic_load(&g_parse_queue.total_dropped)
                              + atomic_load(&g_forward_queue.total_dropped)
                              + atomic_load(&g_store_queue.total_dropped);

        /* packet rate check */
        health_t rate_health = check_packet_rate(prev_packets, curr_packets);
        if (rate_health > s->parse_queue)
            s->parse_queue = rate_health;

        prev_packets = curr_packets;
        s->overall   = aggregate(s);

        /* always print — rate controlled by interval */
        watchdog_print();

        /* escalate on critical */
        if (s->overall == HEALTH_CRITICAL)
            fprintf(stderr, "[watchdog] *** CRITICAL — check system immediately ***\n");
    }

    printf("[watchdog] stopped\n");
    return NULL;
}

int watchdog_init(void)
{
    memset(&g_watchdog_status, 0, sizeof(g_watchdog_status));
    return 0;
}

int watchdog_start(void)
{
    atomic_store(&wd_running, 1);
    int rc = pthread_create(&wd_tid, NULL, watchdog_thread, NULL);
    if (rc != 0) {
        fprintf(stderr, "[watchdog] thread create failed\n");
        return -1;
    }
    return 0;
}

void watchdog_stop(void)
{
    atomic_store(&wd_running, 0);
}

void watchdog_join(void)
{
    pthread_join(wd_tid, NULL);
}