// storage/tdms_writer.h
#ifndef TDMS_WRITER_H
#define TDMS_WRITER_H

#include "../core/job_pool.h"

void tdms_write_sequencer(packet_job_t *job);
void tdms_write_imu(packet_job_t *job);
void tdms_write_navigation(packet_job_t *job);
void tdms_write_control(packet_job_t *job);
void tdms_write_guidance(packet_job_t *job);
void tdms_write_gnss(packet_job_t *job);
void tdms_write_fault(packet_job_t *job);
void tdms_write_health(packet_job_t *job);
void tdms_write_gimbal(packet_job_t *job);
void tdms_write_ecfault(packet_job_t *job);
void tdms_write_motor(packet_job_t *job);
void tdms_write_spi(packet_job_t *job);

#endif