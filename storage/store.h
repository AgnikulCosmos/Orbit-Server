#ifndef STORE_H
#define STORE_H

#include "../core/job_pool.h"

int  store_init_all(void);
void store_close_all(void);

/* store_fn_t implementation — registered in pipe_config */
void store_sequencer(packet_job_t *job);
void store_imu(packet_job_t *job);
void store_nav(packet_job_t *job);
void store_control(packet_job_t *job);
void store_guidance(packet_job_t *job);
void store_gnss(packet_job_t *job);
void store_fault(packet_job_t *job);
void store_health(packet_job_t *job);
void store_gimbal(packet_job_t *job);
void store_ecfault(packet_job_t *job);
void store_motor(packet_job_t *job);
void store_spi(packet_job_t *job);
void store_print_stats(void);

#endif