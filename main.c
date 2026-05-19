#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdatomic.h>
#include "core/job_pool.h"
#include "core/lockfree_queue.h"
#include "core/thread_pool.h"
#include "core/epoll_server.h"
#include "network/forwarder.h"
#include "storage/store.h"
#include "monitor/watchdog.h"
#include "pipeline/pipeline.h"
#include "config/pipe_config.h"
#include "config/server_config.h"
#include "storage/csv_log.h"
#include "network/zmq_publisher.h"

static atomic_int g_running = 1;

static void handle_signal(int sig)
{
    (void)sig;
    printf("\n[main] shutdown signal received\n");
    atomic_store(&g_running, 0);

    /* stop all subsystems */
    epoll_server_stop(&g_epoll_server);
    thread_pool_stop_all();
    watchdog_stop();
}

int main(void)
{
    printf("[main] rocket telemetry server starting\n");
    printf("[main] pipes=%d\n", g_pipe_count);

    signal(SIGINT,  handle_signal);
    signal(SIGTERM, handle_signal);
    signal(SIGPIPE, SIG_IGN);      /* handle broken forward connections gracefully */

    /* ── init order matters ── */

    /* 1. memory — must be first */
    if (job_pool_init(&g_job_pool) < 0) {
        fprintf(stderr, "[main] job_pool_init failed\n");
        return EXIT_FAILURE;
    }

    /* 2. queues */
    queue_init_all();

    /* 3. storage */
    if (store_init_all() < 0) {
        fprintf(stderr, "[main] store_init_all failed\n");
        return EXIT_FAILURE;
    }

    //printf("doing forwarder init all now");
    /* 4. forwarders — non-fatal if destination not ready */
    forwarder_init_all();

    /* 5. thread pools — workers ready before epoll starts */
    if (thread_pool_init_all() < 0) {
        fprintf(stderr, "[main] thread_pool_init_all failed\n");
        return EXIT_FAILURE;
    }

    if (thread_pool_start(&g_parse_pool)   < 0 ||
        thread_pool_start(&g_forward_pool) < 0 ||
        thread_pool_start(&g_store_pool)   < 0) {
        fprintf(stderr, "[main] thread_pool_start failed\n");
        return EXIT_FAILURE;
    }

      zmq_pub_init("tcp://*:7000");

    /* 6. epoll server */
    if (epoll_server_init(&g_epoll_server) < 0) {
        fprintf(stderr, "[main] epoll_server_init failed\n");
        return EXIT_FAILURE;
    }

    if (epoll_server_start(&g_epoll_server) < 0) {
        fprintf(stderr, "[main] epoll_server_start failed\n");
        return EXIT_FAILURE;
    }

    /* 7. watchdog — last, monitors everything above */
    watchdog_init();
    if (watchdog_start() < 0) {
        fprintf(stderr, "[main] watchdog_start failed\n");
        return EXIT_FAILURE;
    }
    
  


    printf("[main] all systems running\n\n");

    /* ── wait for shutdown signal ── */
    epoll_server_join(&g_epoll_server);

    /* ── ordered shutdown ── */
    printf("[main] shutting down\n");

    watchdog_stop();
    watchdog_join();

    thread_pool_stop_all();
    thread_pool_join_all();

    /* final stats */
    printf("\n[main] ── final stats ──\n");
    pipeline_print_stats();
    queue_print_stats();
    store_print_stats();
    epoll_server_print_stats(&g_epoll_server);

    store_close_all();
    
    forwarder_close_all();

    // shutdown:
    zmq_pub_destroy();

    printf("[main] shutdown complete\n");
    return EXIT_SUCCESS;
}