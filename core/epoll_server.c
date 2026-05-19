#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sched.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>
#include "epoll_server.h"
#include "job_pool.h"
#include "lockfree_queue.h"
#include "../network/session.h"
#include "../config/pipe_config.h"
#include "../config/server_config.h"

epoll_server_t g_epoll_server;

/* ─────────────────────────────────────────
   HELPERS
───────────────────────────────────────── */
static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

static int create_listen_socket(uint16_t port)
{
    int fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (fd < 0) {
        fprintf(stderr, "[epoll] socket() failed port=%u: %s\n", port, strerror(errno));
        return -1;
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family      = AF_INET,
        .sin_port        = htons(port),
        .sin_addr.s_addr = INADDR_ANY
    };

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "[epoll] bind() failed port=%u: %s\n", port, strerror(errno));
        close(fd); return -1;
    }

    if (listen(fd, TCP_BACKLOG) < 0) {
        fprintf(stderr, "[epoll] listen() failed port=%u: %s\n", port, strerror(errno));
        close(fd); return -1;
    }

    printf("[epoll] listening on port %u\n", port);
    return fd;
}

static int epoll_add(int epfd, int fd, uint32_t events, void *ctx)
{
    struct epoll_event ev = { .events = events, .data.ptr = ctx };
    return epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev);
}

static void epoll_remove(int epfd, int fd)
{
    epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
}

/* ─────────────────────────────────────────
   ACCEPT
───────────────────────────────────────── */
static void handle_accept(epoll_server_t *srv, epoll_ctx_t *ctx)
{
    struct sockaddr_in addr;
    socklen_t addrlen = sizeof(addr);

    int client_fd = accept4(ctx->fd, (struct sockaddr*)&addr, &addrlen, SOCK_NONBLOCK);
    if (client_fd < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK)
            fprintf(stderr, "[epoll] accept() failed: %s\n", strerror(errno));
        return;
    }

    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip));

    /* O(1) session alloc via hash map */
    session_t *sess = session_alloc(client_fd, ctx->cfg, ip);
    if (!sess) {
        fprintf(stderr, "[epoll] session table full — rejecting fd=%d\n", client_fd);
        close(client_fd);
        atomic_fetch_add(&srv->total_errors, 1);
        return;
    }

    /* epoll ctx stored in session — no separate ctx array needed */
    epoll_ctx_t *client_ctx = (epoll_ctx_t*)&sess->epoll_ctx;
    client_ctx->type = FD_TYPE_CLIENT;
    client_ctx->fd   = client_fd;
    client_ctx->cfg  = ctx->cfg;

    if (epoll_add(srv->epfd, client_fd, EPOLLIN | EPOLLET, client_ctx) < 0) {
        fprintf(stderr, "[epoll] epoll_ctl add client failed: %s\n", strerror(errno));
        session_free(sess);
        close(client_fd);
        return;
    }

    atomic_fetch_add(&srv->total_connections, 1);
}

/* ─────────────────────────────────────────
   DATA — edge triggered, drain until EAGAIN
───────────────────────────────────────── */
static void handle_data(epoll_server_t *srv, epoll_ctx_t *ctx)
{
    /* O(1) lookup */
    session_t *sess = session_find(ctx->fd);
    if (!sess) {
        fprintf(stderr, "[epoll] no session for fd=%d\n", ctx->fd);
        return;
    }

    for (;;) {
        size_t  want = sess->cfg->packet_size - sess->buf_len;
        ssize_t n    = recv(ctx->fd, sess->buf + sess->buf_len, want, 0);

        if (n > 0) {
            sess->buf_len        += (size_t)n;
            sess->last_active_ns  = now_ns();

            if (sess->buf_len >= sess->cfg->packet_size) {

                packet_job_t *job = job_pool_acquire(&g_job_pool);
                if (!job) {
                    fprintf(stderr, "[epoll] job pool exhausted — packet dropped\n");
                    sess->packets_dropped++;
                    atomic_fetch_add(&srv->total_errors, 1);
                } else {
                    memcpy(job->raw, sess->buf, sess->cfg->packet_size);
                    job->data_len = sess->cfg->packet_size;
                    job->cfg      = sess->cfg;
                    job->src_fd   = ctx->fd;
                    job->dst_fd   = sess->dst_fd;
                    job->recv_ns  = sess->last_active_ns;

                    if (!queue_push(&g_parse_queue, job)) {
                        fprintf(stderr, "[epoll] parse queue full — packet dropped\n");
                        job_pool_release(&g_job_pool, job);
                        sess->packets_dropped++;
                        atomic_fetch_add(&srv->total_errors, 1);
                    } else {
                        sess->packets_recv++;
                        atomic_fetch_add(&srv->total_packets, 1);
                    }
                }

                sess->buf_len = 0;
            }

        } else if (n == 0) {
            printf("[epoll] client disconnected fd=%d pipe=%s\n",
                   ctx->fd, ctx->cfg->name);
            epoll_remove(srv->epfd, ctx->fd);
            close(ctx->fd);
            session_free(sess);
            return;

        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            fprintf(stderr, "[epoll] recv() error fd=%d: %s\n",
                    ctx->fd, strerror(errno));
            epoll_remove(srv->epfd, ctx->fd);
            close(ctx->fd);
            session_free(sess);
            atomic_fetch_add(&srv->total_errors, 1);
            return;
        }
    }
}

/* ─────────────────────────────────────────
   EVENT LOOP
───────────────────────────────────────── */
static void *epoll_thread(void *arg)
{
    epoll_server_t *srv = (epoll_server_t*)arg;

    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(EPOLL_CORE, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpuset), &cpuset);

    struct sched_param param = { .sched_priority = EPOLL_SCHED_PRIORITY };
    if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &param) != 0)
        fprintf(stderr, "[epoll] WARNING: RT priority failed — run as root\n");

    printf("[epoll] event loop started on core %d\n", EPOLL_CORE);

    struct epoll_event events[EPOLL_MAX_EVENTS];

    while (atomic_load_explicit(&srv->running, memory_order_relaxed)) {

        int n = epoll_wait(srv->epfd, events, EPOLL_MAX_EVENTS, EPOLL_TIMEOUT_MS);

        if (n < 0) {
            if (errno == EINTR) continue;
            fprintf(stderr, "[epoll] epoll_wait error: %s\n", strerror(errno));
            break;
        }

        for (int i = 0; i < n; i++) {
            epoll_ctx_t *ctx = (epoll_ctx_t*)events[i].data.ptr;

            if (events[i].events & (EPOLLERR | EPOLLHUP)) {
                if (ctx->type == FD_TYPE_CLIENT)
                    handle_data(srv, ctx);
                continue;
            }

            if (ctx->type == FD_TYPE_LISTEN)
                handle_accept(srv, ctx);
            else
                handle_data(srv, ctx);
        }
    }

    printf("[epoll] event loop stopped\n");
    return NULL;
}

/* ─────────────────────────────────────────
   INIT / START / STOP / JOIN
───────────────────────────────────────── */
int epoll_server_init(epoll_server_t *srv)
{
    if (!srv) return -1;

    memset(srv, 0, sizeof(*srv));
    session_table_init();

    atomic_store(&srv->running,           1);
    atomic_store(&srv->total_connections, 0);
    atomic_store(&srv->total_packets,     0);
    atomic_store(&srv->total_errors,      0);

    srv->epfd = epoll_create1(0);
    if (srv->epfd < 0) {
        fprintf(stderr, "[epoll] epoll_create1 failed: %s\n", strerror(errno));
        return -1;
    }

    srv->pipe_count = g_pipe_count;

    for (int i = 0; i < g_pipe_count; i++) {
        int fd = create_listen_socket(g_pipes[i].src_port);
        if (fd < 0) return -1;

        srv->listen_fds[i]       = fd;
        srv->listen_ctxs[i].type = FD_TYPE_LISTEN;
        srv->listen_ctxs[i].fd   = fd;
        srv->listen_ctxs[i].cfg  = &g_pipes[i];

        if (epoll_add(srv->epfd, fd, EPOLLIN, &srv->listen_ctxs[i]) < 0) {
            fprintf(stderr, "[epoll] epoll_ctl add listen failed: %s\n", strerror(errno));
            return -1;
        }
    }

    printf("[epoll] server initialised — %d pipe(s)\n", g_pipe_count);
    return 0;
}

int epoll_server_start(epoll_server_t *srv)
{
    int rc = pthread_create(&srv->tid, NULL, epoll_thread, srv);
    if (rc != 0) {
        fprintf(stderr, "[epoll] thread create failed: %s\n", strerror(rc));
        return -1;
    }
    return 0;
}

void epoll_server_stop(epoll_server_t *srv)
{
    atomic_store(&srv->running, 0);
    printf("[epoll] stop signalled\n");
}

void epoll_server_join(epoll_server_t *srv)
{
    pthread_join(srv->tid, NULL);
    for (int i = 0; i < srv->pipe_count; i++)
        if (srv->listen_fds[i] >= 0)
            close(srv->listen_fds[i]);
    close(srv->epfd);
    printf("[epoll] server shut down\n");
}

void epoll_server_print_stats(epoll_server_t *srv)
{
    printf("[epoll] connections=%u packets=%u errors=%u pool_in_use=%u\n",
           atomic_load(&srv->total_connections),
           atomic_load(&srv->total_packets),
           atomic_load(&srv->total_errors),
           job_pool_in_use(&g_job_pool));
    session_print_stats();
}