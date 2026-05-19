#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>
#include "binlog.h"
#include "../config/pipe_config.h"
#include "../config/server_config.h"

binlog_t g_binlogs[256];   /* one per pipe */

/* ── build log file path: logs/pipename_port_YYYYMMDD_HHMMSS.bin ── */
static void build_path(char *out, size_t outlen, const char *name, uint16_t port)
{
    time_t now = time(NULL);
    struct tm *t = gmtime(&now);
    snprintf(out, outlen, "%s/%s_%u_%04d%02d%02d_%02d%02d%02d.bin",
             BINLOG_DIR, name, port,
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);
}

int binlog_init_all(void)
{
    /* ensure log directory exists */
    mkdir(BINLOG_DIR, 0755);

    memset(g_binlogs, 0, sizeof(g_binlogs));

    for (int i = 0; i < g_pipe_count; i++) {
        binlog_t *b = &g_binlogs[i];
        b->pipe_name = g_pipes[i].name;

        build_path(b->path, sizeof(b->path),
                   g_pipes[i].name, g_pipes[i].src_port);

        b->fp = fopen(b->path, "wb");
        if (!b->fp) {
            fprintf(stderr, "[binlog] open failed %s: %s\n",
                    b->path, strerror(errno));
            return -1;
        }

        printf("[binlog] %s → %s\n", b->pipe_name, b->path);
    }
    return 0;
}

void binlog_close_all(void)
{
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_binlogs[i].fp) {
            fflush(g_binlogs[i].fp);
            fclose(g_binlogs[i].fp);
            g_binlogs[i].fp = NULL;
        }
    }
}

/* ── write with flush — O_DSYNC alternative ── */
int binlog_write(binlog_t *b, const uint8_t *data, size_t len)
{
    if (!b || !b->fp || !data) return -1;

    if (fwrite(data, 1, len, b->fp) != len) {
        fprintf(stderr, "[binlog] %s write failed: %s\n",
                b->pipe_name, strerror(errno));
        return -1;
    }

    /* periodic flush every 64 packets — balance durability vs overhead */
    if ((b->packets_written & 63) == 0)
        fflush(b->fp);

    b->bytes_written   += len;
    b->packets_written++;

    /* rotate if exceeds size limit */
    if (b->bytes_written >= (uint64_t)BINLOG_MAX_SIZE_MB * 1024 * 1024) {
        fclose(b->fp);
        build_path(b->path, sizeof(b->path), b->pipe_name, 0);
        b->fp = fopen(b->path, "wb");
        b->bytes_written = 0;
        printf("[binlog] %s rotated → %s\n", b->pipe_name, b->path);
    }

    return 0;
}

void binlog_print_stats(void)
{
    for (int i = 0; i < g_pipe_count; i++) {
        binlog_t *b = &g_binlogs[i];
        printf("[binlog] %-20s packets=%u bytes=%llu\n",
               b->pipe_name, b->packets_written,
               (unsigned long long)b->bytes_written);
    }
}

static binlog_t *find_binlog(pipe_config_t *cfg)
{
    for (int i = 0; i < g_pipe_count; i++)
        if (g_pipes[i].src_port == cfg->src_port)
            return &g_binlogs[i];
    return NULL;
}

void binlog_writer(packet_job_t *job)
{
    binlog_t *b = find_binlog(job->cfg);
    if (!b) {
        fprintf(stderr, "[binlog] no log for pipe %s\n", job->cfg->name);
        return;
    }
    if (binlog_write(b, job->raw, job->data_len) < 0)
        fprintf(stderr, "[binlog] write failed pipe=%s\n", job->cfg->name);
}