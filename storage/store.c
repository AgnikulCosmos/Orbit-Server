#include <stdio.h>
#include <string.h>
#include "store.h"
#include "binlog.h"
#include "csv_log.h"
#include "tdms_writer.h"
#include "../pipeline/converters.h"
#include "../config/pipe_config.h"
#include "../config/server_config.h"
#include "tdms_writer.h"
#include "tdms_core.h"



int store_init_all(void)
{
   // return binlog_init_all();
    //return csv_init_all();
    //printf("tdms init triggered");
    tdms_init_all();

}

void store_close_all(void)
{
   // binlog_close_all();
  // csv_close_all();
    tdms_close_all();
}

/* ── store_fn_t — write converted packet to binary log ── */
void store_sequencer(packet_job_t *job)
{
    if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}

void store_imu(packet_job_t *job)
{
    if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}

void store_nav(packet_job_t *job)
{
   if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}

void store_control(packet_job_t *job)
{
    if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}
void store_guidance(packet_job_t *job)
{
    if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}
void store_gnss(packet_job_t *job)
{
   if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}

void store_fault(packet_job_t *job)
{
   if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}
void store_health(packet_job_t *job)
{
    if (!job || !job->cfg) return;
    if (job->cfg->writer)
        job->cfg->writer(job);
}
void store_gimbal(packet_job_t *job)
{
    if(!job || !job->cfg) return;
    if(job->cfg->writer)
        job->cfg->writer(job);
}

void store_ecfault(packet_job_t *job)
{
     if(!job || !job->cfg) return;
     if(job->cfg->writer)
        job->cfg->writer(job);
}

void store_motor(packet_job_t *job)
{
     if(!job || !job->cfg) return;
     if(job->cfg->writer)
        job->cfg->writer(job);
}

void store_spi(packet_job_t *job)
{
   
     if(!job || !job->cfg) return;
     if(job->cfg->writer)
        job->cfg->writer(job);

}

void store_print_stats(void)
{
    binlog_print_stats();
}