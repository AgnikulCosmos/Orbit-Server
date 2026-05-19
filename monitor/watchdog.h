#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <stdint.h>
#include <pthread.h>

typedef enum {
    HEALTH_OK      = 0,
    HEALTH_WARN    = 1,
    HEALTH_CRITICAL= 2
} health_t;

typedef struct {
    health_t        overall;
    health_t        parse_queue;
    health_t        forward_queue;
    health_t        store_queue;
    health_t        job_pool;
    health_t        workers;
    uint32_t        dropped_total;
} watchdog_status_t;

extern watchdog_status_t g_watchdog_status;

int  watchdog_init(void);
int  watchdog_start(void);
void watchdog_stop(void);
void watchdog_join(void);
void watchdog_print(void);

#endif