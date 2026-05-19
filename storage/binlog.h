#ifndef BINLOG_H
#define BINLOG_H

#include <stdio.h>
#include <stdint.h>
#include "../core/job_pool.h"

/* one binary log file per pipe */
typedef struct {
    FILE       *fp;
    char        path[256];
    const char *pipe_name;
    uint64_t    bytes_written;
    uint32_t    packets_written;
} binlog_t;

extern binlog_t g_binlogs[];

int  binlog_init_all(void);
void binlog_close_all(void);
int  binlog_write(binlog_t *log, const uint8_t *data, size_t len);
void binlog_print_stats(void);
void binlog_writer(packet_job_t *job);
#endif