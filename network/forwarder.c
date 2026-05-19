#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "forwarder.h"
#include "../pipeline/converters.h"
#include "../config/pipe_config.h"
#include "../config/server_config.h"
#include "../config/packets.h"

forwarder_t g_forwarders[MAX_CONNECTIONS];

/* ── connect outbound TCP ── */
static int forwarder_connect(forwarder_t *f)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port   = htons(f->dst_port)
    };

    if (inet_pton(AF_INET, f->dst_ip, &addr.sin_addr) <= 0) {
        close(fd); return -1;
    }

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "[forwarder] %s connect %s:%u failed: %s\n",
                f->pipe_name, f->dst_ip, f->dst_port, strerror(errno));
        close(fd); return -1;
    }

    printf("[forwarder] %s connected → %s:%u\n",
           f->pipe_name, f->dst_ip, f->dst_port);
    f->fd = fd;
    return 0;
}

/* ── init one forwarder per pipe ── */
int forwarder_init_all(void)
{
    memset(g_forwarders, 0, sizeof(g_forwarders));

    for (int i = 0; i < g_pipe_count; i++) {
        g_forwarders[i].fd        = -1;
        g_forwarders[i].dst_port  = g_pipes[i].dst_port;
        g_forwarders[i].dst_ip    = g_pipes[i].dst_ip;
        g_forwarders[i].pipe_name = g_pipes[i].name;

        /* attempt initial connect — non-fatal if destination not ready */
        forwarder_connect(&g_forwarders[i]);
    }
    return 0;
}

void forwarder_close_all(void)
{
    for (int i = 0; i < g_pipe_count; i++)
        if (g_forwarders[i].fd >= 0) {
            close(g_forwarders[i].fd);
            g_forwarders[i].fd = -1;
        }
}

/* ── send with reconnect on failure ── */
static int send_all(forwarder_t *f, const uint8_t *buf, size_t len)
{
    if (f->fd < 0)
        if (forwarder_connect(f) < 0) return -1;

    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(f->fd, buf + sent, len - sent, MSG_NOSIGNAL);
        if (n <= 0) {
            fprintf(stderr, "[forwarder] %s send failed — reconnecting\n",
                    f->pipe_name);
            close(f->fd); f->fd = -1;
            if (forwarder_connect(f) < 0) return -1;
            continue;
        }
        sent += (size_t)n;
    }
    return 0;
}

/* ── forward_fn_t — registered in pipe_config ── */
void forward_sequencer(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(sequencer_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_imu(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(imu_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_nav(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(navigation_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_control(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(control_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_guidance(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(guidance_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_gnss(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(gnss_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_fault(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(fault_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_health(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(health_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_gimbal(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(gimbal_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}
void forward_ecfault(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(ec_fault_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_motor(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(motor_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}

void forward_spi(packet_job_t *job)
{
    if (!job || !job->cfg) return;

    /* find forwarder for this pipe */
    forwarder_t *f = NULL;
    for (int i = 0; i < g_pipe_count; i++) {
        if (g_pipes[i].src_port == job->cfg->src_port) {
            f = &g_forwarders[i]; break;
        }
    }
    if (!f) return;

    /* send converted output */
    if (send_all(f, job->converted, sizeof(spi_ipc_t)) < 0)
        fprintf(stderr, "[forwarder] %s drop — no connection\n", f->pipe_name);
}