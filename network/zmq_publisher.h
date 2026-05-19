#ifndef ZMQ_PUBLISHER_H
#define ZMQ_PUBLISHER_H

#include <stdint.h>
#include <stddef.h>

/* ─────────────────────────────────────────
   SINGLE PUB SOCKET — one for all pipes
   Topic prefix = pipe name
   e.g. "imu <binary bytes>"
───────────────────────────────────────── */

int  zmq_pub_init(const char *endpoint);   /* call once in main */
void zmq_pub_send(const char *topic,
                  const uint8_t *data,
                  size_t len);             /* called per packet */
void zmq_pub_destroy(void);               /* call on shutdown */

/* stats */
unsigned long zmq_pub_sent(void);
unsigned long zmq_pub_dropped(void);

#endif /* ZMQ_PUBLISHER_H */