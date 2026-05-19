#ifndef PIPELINE_H
#define PIPELINE_H

#include "../core/job_pool.h"

/* ─────────────────────────────────────────
   PIPELINE — orchestrates all stages
   Called by thread pool workers via dispatch

   Stage 1 — parse   : raw bytes → sequencer_ipc_t
   Stage 2 — convert : sequencer_ipc_t → converted_sequencer_t
   Stage 3 — forward : push to forward queue
   Stage 4 — store   : push to store queue

   parse and convert run in parse workers
   forward runs in forward workers
   store   runs in store workers
───────────────────────────────────────── */

/* ─────────────────────────────────────────
   STAGE HANDLERS
   Called by thread_pool dispatch — one per role
───────────────────────────────────────── */
void pipeline_handle_parse  (packet_job_t *job);   /* WORKER_PARSE   */
void pipeline_handle_forward(packet_job_t *job);   /* WORKER_FORWARD */
void pipeline_handle_store  (packet_job_t *job);   /* WORKER_STORE   */

/* ─────────────────────────────────────────
   STATS — accumulated per stage
───────────────────────────────────────── */
typedef struct {
    unsigned long   parsed_ok;
    unsigned long   parsed_fail;
    unsigned long   converted_ok;
    unsigned long   converted_fail;
    unsigned long   forwarded_ok;
    unsigned long   forwarded_fail;
    unsigned long   stored_ok;
    unsigned long   stored_fail;
} pipeline_stats_t;

extern pipeline_stats_t g_pipeline_stats;

void pipeline_print_stats(void);

#endif /* PIPELINE_H */