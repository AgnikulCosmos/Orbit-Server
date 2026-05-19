#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include "session.h"
#include "../config/server_config.h"

/* ─────────────────────────────────────────
   TABLE — static, no heap
───────────────────────────────────────── */
static session_t  s_table[SESSION_TABLE_SIZE];
static uint32_t   s_active = 0;

/* ─────────────────────────────────────────
   HELPERS
───────────────────────────────────────── */
static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

/* hash fd → table index — open addressing */
static inline uint32_t hash_fd(int fd)
{
    return (uint32_t)fd & SESSION_TABLE_MASK;
}

/* probe — linear probe on collision */
static session_t *probe_find(int fd)
{
    uint32_t idx = hash_fd(fd);
    for (uint32_t i = 0; i < SESSION_TABLE_SIZE; i++) {
        uint32_t slot = (idx + i) & SESSION_TABLE_MASK;
        if (s_table[slot].fd == fd)
            return &s_table[slot];
        if (s_table[slot].fd == -1)
            return NULL;    /* empty slot — not found */
    }
    return NULL;
}

static session_t *probe_alloc(int fd)
{
    uint32_t idx = hash_fd(fd);
    for (uint32_t i = 0; i < SESSION_TABLE_SIZE; i++) {
        uint32_t slot = (idx + i) & SESSION_TABLE_MASK;
        if (s_table[slot].fd == -1)
            return &s_table[slot];
    }
    return NULL;    /* table full */
}

/* ─────────────────────────────────────────
   INIT
───────────────────────────────────────── */
void session_table_init(void)
{
    for (int i = 0; i < SESSION_TABLE_SIZE; i++) {
        s_table[i].fd     = -1;
        s_table[i].dst_fd = -1;
    }
    s_active = 0;
    printf("[session] table initialised — capacity=%d\n", SESSION_TABLE_SIZE);
}

/* ─────────────────────────────────────────
   ALLOC — O(1) average
───────────────────────────────────────── */
session_t *session_alloc(int fd, pipe_config_t *cfg, const char *peer_ip)
{
    session_t *s = probe_alloc(fd);
    if (!s) {
        fprintf(stderr, "[session] table full — cannot alloc fd=%d\n", fd);
        return NULL;
    }

    s->fd               = fd;
    s->dst_fd           = -1;
    s->cfg              = cfg;
    s->buf_len          = 0;
    s->packets_recv     = 0;
    s->packets_dropped  = 0;
    s->last_active_ns   = now_ns();

    strncpy(s->peer_ip, peer_ip ? peer_ip : "unknown", sizeof(s->peer_ip) - 1);
    s->peer_ip[sizeof(s->peer_ip) - 1] = '\0';

    memset(s->buf, 0, sizeof(s->buf));

    s_active++;

    printf("[session] alloc fd=%d ip=%s pipe=%s active=%u\n",
           fd, s->peer_ip, cfg->name, s_active);

    return s;
}

/* ─────────────────────────────────────────
   FIND — O(1) average
───────────────────────────────────────── */
session_t *session_find(int fd)
{
    return probe_find(fd);
}

/* ─────────────────────────────────────────
   FREE
───────────────────────────────────────── */
void session_free(session_t *s)
{
    if (!s || s->fd == -1) return;

    printf("[session] free fd=%d ip=%s pipe=%s recv=%u dropped=%u\n",
           s->fd, s->peer_ip,
           s->cfg ? s->cfg->name : "?",
           s->packets_recv,
           s->packets_dropped);

    if (s->dst_fd >= 0) {
        close(s->dst_fd);
        s->dst_fd = -1;
    }

    s->fd  = -1;
    s->cfg = NULL;

    if (s_active > 0) s_active--;
}

/* ─────────────────────────────────────────
   TIMEOUT SWEEP — called by watchdog
   Returns number of sessions timed out
───────────────────────────────────────── */
int session_check_timeouts(uint64_t timeout_ns)
{
    uint64_t now  = now_ns();
    int      timed_out = 0;

    for (int i = 0; i < SESSION_TABLE_SIZE; i++) {
        session_t *s = &s_table[i];
        if (s->fd == -1) continue;

        if ((now - s->last_active_ns) > timeout_ns) {
            fprintf(stderr, "[session] timeout fd=%d ip=%s pipe=%s — closing\n",
                    s->fd, s->peer_ip,
                    s->cfg ? s->cfg->name : "?");
            close(s->fd);
            session_free(s);
            timed_out++;
        }
    }

    return timed_out;
}

/* ─────────────────────────────────────────
   STATS
───────────────────────────────────────── */
uint32_t session_active_count(void)
{
    return s_active;
}

void session_print_stats(void)
{
    printf("[session] active=%u capacity=%d\n", s_active, SESSION_TABLE_SIZE);

    for (int i = 0; i < SESSION_TABLE_SIZE; i++) {
        session_t *s = &s_table[i];
        if (s->fd == -1) continue;
        printf("[session]   fd=%d ip=%-15s pipe=%-16s recv=%u dropped=%u\n",
               s->fd, s->peer_ip,
               s->cfg ? s->cfg->name : "?",
               s->packets_recv,
               s->packets_dropped);
    }
}