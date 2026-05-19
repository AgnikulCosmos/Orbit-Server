#ifndef ZMQ_FORWARDER_H
#define ZMQ_FORWARDER_H

#include "../core/job_pool.h"

void zmq_forward_sequencer (packet_job_t *job);
void zmq_forward_imu       (packet_job_t *job);
void zmq_forward_navigation(packet_job_t *job);
void zmq_forward_control   (packet_job_t *job);
void zmq_forward_guidance  (packet_job_t *job);
void zmq_forward_gnss      (packet_job_t *job);
void zmq_forward_fault     (packet_job_t *job);
void zmq_forward_health    (packet_job_t *job);
void zmq_forward_gimbal    (packet_job_t *job);
void zmq_forward_ecfault   (packet_job_t *job);
void zmq_forward_motor     (packet_job_t *job);
void zmq_forward_spi       (packet_job_t *job);

#endif