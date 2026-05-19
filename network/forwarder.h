#ifndef FORWARDER_H
#define FORWARDER_H

#include <stdint.h>
#include "../core/job_pool.h"
#include "../config/pipe_config.h"

/* one outbound connection per pipe */
typedef struct {
    int         fd;         /* outbound socket, -1 = disconnected */
    uint16_t    dst_port;
    const char *dst_ip;
    const char *pipe_name;
} forwarder_t;

extern forwarder_t g_forwarders[]; /* one per pipe, sized at init */

int  forwarder_init_all(void);
void forwarder_close_all(void);

/* forward_fn_t implementation — registered in pipe_config */
void forward_sequencer(packet_job_t *job);
void forward_imu(packet_job_t *job);
void forward_nav(packet_job_t *job);
void forward_control(packet_job_t *job);
void forward_guidance(packet_job_t *job);
void forward_gnss(packet_job_t *job);
void forward_fault(packet_job_t *job);
void forward_health(packet_job_t *job);
void forward_gimbal(packet_job_t *job);
void forward_ecfault(packet_job_t *job);
void forward_motor(packet_job_t *job);
void forward_spi(packet_job_t *job);
#endif