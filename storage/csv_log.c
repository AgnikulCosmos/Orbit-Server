// storage/csv_writer.c
#include <stdio.h>
#include "csv_log.h"
#include "../config/pipe_config.h"

static FILE *csv_files[256];

int csv_init_all(void)
{
    for (int i = 0; i < g_pipe_count; i++) {
        char path[256];
        snprintf(path, sizeof(path), "./logs/%s.csv", g_pipes[i].name);
        csv_files[i] = fopen(path, "w");
        if (!csv_files[i]) return -1;
        printf("[csv] %s → %s\n", g_pipes[i].name, path);
    }
    return 0;
}

void csv_close_all(void)
{
    for (int i = 0; i < g_pipe_count; i++)
        if (csv_files[i]) { fflush(csv_files[i]); fclose(csv_files[i]); }
}

void csv_writer(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find file for this pipe */
    FILE *f = NULL;
    for (int i = 0; i < g_pipe_count; i++)
        if (g_pipes[i].src_port == job->cfg->src_port)
            { f = csv_files[i]; break; }
    if (!f) return;

    /* write raw bytes as comma separated decimal values */
    for (size_t i = 0; i < job->data_len; i++) {
        fprintf(f, "%u", job->raw[i]);
        if (i < job->data_len - 1) fprintf(f, ",");
    }
    fprintf(f, "\n");
}