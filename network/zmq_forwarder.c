#include "zmq_forwarder.h"
#include "zmq_publisher.h"
#include "../config/packets.h"
#include "../core/job_pool.h"
#include "../config/pipe_config.h"

/* ─────────────────────────────────────────
   Each function:
   1. casts job->converted to correct struct
   2. sends topic + binary data via ZMQ PUB
   Topic = pipe name — subscriber filters on it
───────────────────────────────────────── */

void zmq_forward_sequencer(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(sequencer_ipc_t));
}

void zmq_forward_imu(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(imu_ipc_t));
}

void zmq_forward_navigation(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(navigation_ipc_t));
}

void zmq_forward_control(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(control_ipc_t));
}

void zmq_forward_guidance(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(guidance_ipc_t));
}

void zmq_forward_gnss(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(gnss_ipc_t));
}

void zmq_forward_fault(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(fault_ipc_t));
}

void zmq_forward_health(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(health_ipc_t));
}

void zmq_forward_gimbal(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(gimbal_ipc_t));
}

void zmq_forward_ecfault(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(ec_fault_ipc_t));
}

void zmq_forward_motor(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(motor_ipc_t));
}

void zmq_forward_spi(packet_job_t *job)
{
    if (!job) return;
    zmq_pub_send(job->cfg->name, job->converted, sizeof(spi_ipc_t));
}