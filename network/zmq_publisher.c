#include <stdio.h>
#include <string.h>
#include <stdatomic.h>
#include <pthread.h>
#include <zmq.h>
#include "zmq_publisher.h"

static void         *g_ctx    = NULL;
static void         *g_socket = NULL;
static atomic_ulong  g_sent    = 0;
static atomic_ulong  g_dropped = 0;
static pthread_mutex_t zmq_lock = PTHREAD_MUTEX_INITIALIZER;

int zmq_pub_init(const char *endpoint)
{
    if (!endpoint) return -1;

    g_ctx = zmq_ctx_new();
    if (!g_ctx) {
        fprintf(stderr, "[zmq] context create failed\n");
        return -1;
    }

    g_socket = zmq_socket(g_ctx, ZMQ_PUB);
    if (!g_socket) {
        fprintf(stderr, "[zmq] socket create failed\n");
        zmq_ctx_destroy(g_ctx);
        return -1;
    }

    int hwm = 1000;
    zmq_setsockopt(g_socket, ZMQ_SNDHWM, &hwm, sizeof(hwm));

    int timeout = 0;
    zmq_setsockopt(g_socket, ZMQ_SNDTIMEO, &timeout, sizeof(timeout));

    if (zmq_bind(g_socket, endpoint) < 0) {
        fprintf(stderr, "[zmq] bind failed on %s: %s\n",
                endpoint, zmq_strerror(zmq_errno()));
        zmq_close(g_socket);
        zmq_ctx_destroy(g_ctx);
        return -1;
    }

    printf("[zmq] publisher bound to %s\n", endpoint);
    return 0;
}

void zmq_pub_send(const char *topic, const uint8_t *data, size_t len)
{
    if (!g_socket || !topic || !data || len == 0) return;

    pthread_mutex_lock(&zmq_lock);

    int rc = zmq_send(g_socket, topic, strlen(topic), ZMQ_SNDMORE | ZMQ_NOBLOCK);
    if (rc < 0) {
        pthread_mutex_unlock(&zmq_lock);
        atomic_fetch_add(&g_dropped, 1);
        return;
    }

    rc = zmq_send(g_socket, data, len, ZMQ_NOBLOCK);
    
    pthread_mutex_unlock(&zmq_lock);

    if (rc < 0)
        atomic_fetch_add(&g_dropped, 1);
    else
        atomic_fetch_add(&g_sent, 1);
}

void zmq_pub_destroy(void)
{
    if (g_socket) { zmq_close(g_socket);     g_socket = NULL; }
    if (g_ctx)    { zmq_ctx_destroy(g_ctx);  g_ctx    = NULL; }
    printf("[zmq] publisher destroyed — sent=%lu dropped=%lu\n",
           atomic_load(&g_sent), atomic_load(&g_dropped));
}

unsigned long zmq_pub_sent(void)    { return atomic_load(&g_sent);    }
unsigned long zmq_pub_dropped(void) { return atomic_load(&g_dropped); }