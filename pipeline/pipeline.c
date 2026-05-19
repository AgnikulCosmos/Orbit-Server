#include <stdio.h>
#include <string.h>
#include <time.h>
#include "pipeline.h"
#include "parsers.h"
#include "converters.h"
#include "../core/job_pool.h"
#include "../core/lockfree_queue.h"
#include "../config/pipe_config.h"
#include "../config/server_config.h"
#include "converters.h"


/* ─────────────────────────────────────────
   GLOBAL STATS
───────────────────────────────────────── */
pipeline_stats_t g_pipeline_stats = {0};

/* ─────────────────────────────────────────
   HELPERS
───────────────────────────────────────── */
static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

/* ─────────────────────────────────────────
   STAGE 1 — PARSE + CONVERT
   Called by WORKER_PARSE threads

   Flow:
     job->raw         → parse_sequencer()  → job->converted (as sequencer_ipc_t)
     job->converted   → convert_sequencer() → job->converted (as converted_sequencer_t)

     On success → push to BOTH forward_queue and store_queue
     On failure → release job back to pool immediately
───────────────────────────────────────── */
void pipeline_handle_parse(packet_job_t *job)
{
    if (!job) return;

    atomic_store(&job->state, JOB_PARSING);

    /* ── PARSE ── */
    int pr = job->cfg->parser(job->raw, job->raw, job->data_len);

    if (pr != PARSE_OK) {
        fprintf(stderr, "[pipeline] parse FAIL fd=%d reason=%d\n", job->src_fd, pr);
        g_pipeline_stats.parsed_fail++;
        job_pool_release(&g_job_pool, job);
        return;
    }
    g_pipeline_stats.parsed_ok++;
    job->checksum_valid = 1;

    /* ── CONVERT ──
       Write converted_sequencer_t into job->converted buffer.
       Size of converted_sequencer_t <= MAX_PACKET_SIZE — guaranteed
       by static assert in server_config.h (add when struct finalised).
    ── */
    atomic_store(&job->state, JOB_CONVERTING);

    int cr = job->cfg->converter(job->raw, job->converted);

    if (cr != CONVERT_OK) {
        fprintf(stderr, "[pipeline] convert FAIL fd=%d reason=%d\n", job->src_fd, cr);
        g_pipeline_stats.converted_fail++;
        job_pool_release(&g_job_pool, job);
        return;
    }
    g_pipeline_stats.converted_ok++;
    job->parse_ns = now_ns();

    /* ── log if debug ── */
   

    /* ── DISPATCH TO FORWARD QUEUE (hot path) ── */
    atomic_store(&job->state, JOB_FORWARDING);

    if (job->cfg && job->cfg->forward) {
        if (!queue_push(&g_forward_queue, job)) {
            fprintf(stderr, "[pipeline] forward queue full — packet dropped fd=%d\n",
                    job->src_fd);
            g_pipeline_stats.forwarded_fail++;
            job_pool_release(&g_job_pool, job);
            return;
        }
    }

    /* ── DISPATCH TO STORE QUEUE (cold path) ──
       Store gets its own copy — job stays in flight until
       both forward and store complete.

       For now: single job shared between forward and store.
       Phase 3: dual-job pattern if forward/store timing diverges.
    ── */
    if (job->cfg && job->cfg->store) {
        atomic_store(&job->state, JOB_STORING);
        if (!queue_push(&g_store_queue, job)) {
            fprintf(stderr, "[pipeline] store queue full — storage dropped fd=%d\n",
                    job->src_fd);
            g_pipeline_stats.stored_fail++;
            /* not fatal — forward already queued */
        }
    }

    /* if no forward and no store — release immediately */
    if ((!job->cfg || !job->cfg->forward) &&
        (!job->cfg || !job->cfg->store)) {
        job_pool_release(&g_job_pool, job);
    }
}

/* ─────────────────────────────────────────
   STAGE 2 — FORWARD
   Called by WORKER_FORWARD threads
   Delegates to cfg->forward() — defined in forwarder.c
───────────────────────────────────────── */
void pipeline_handle_forward(packet_job_t *job)
{
    if (!job) return;

    if (job->cfg && job->cfg->forward) {
        job->cfg->forward(job);
        g_pipeline_stats.forwarded_ok++;
    }

    job->forward_ns = now_ns();

    /* release job after forward — store has its own reference path */
    if (!job->cfg || !job->cfg->store)
        job_pool_release(&g_job_pool, job);
    else
        atomic_store(&job->state, JOB_STORING);
}

/* ─────────────────────────────────────────
   STAGE 3 — STORE
   Called by WORKER_STORE threads
   Delegates to cfg->store() — defined in store.c
───────────────────────────────────────── */
void pipeline_handle_store(packet_job_t *job)
{
    if (!job) return;

    if (job->cfg && job->cfg->store) {
        job->cfg->store(job);
        g_pipeline_stats.stored_ok++;
    }

    /* store is last stage — always release job */
    atomic_store(&job->state, JOB_DONE);
    job_pool_release(&g_job_pool, job);
}

/* ─────────────────────────────────────────
   STATS
───────────────────────────────────────── */
void pipeline_print_stats(void)
{
    pipeline_stats_t *s = &g_pipeline_stats;
    printf("[pipeline] parse:   ok=%-8lu fail=%-8lu\n", s->parsed_ok,    s->parsed_fail);
    printf("[pipeline] convert: ok=%-8lu fail=%-8lu\n", s->converted_ok, s->converted_fail);
    printf("[pipeline] forward: ok=%-8lu fail=%-8lu\n", s->forwarded_ok, s->forwarded_fail);
    printf("[pipeline] store:   ok=%-8lu fail=%-8lu\n", s->stored_ok,    s->stored_fail);
}