CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pthread -O2 -I.
LDFLAGS = -lpthread -lzmq
TARGET  = imcs_server

SRCS =  main.c \
        config/pipe_config.c \
        core/job_pool.c \
        core/lockfree_queue.c \
        core/thread_pool.c \
        core/epoll_server.c \
        pipeline/parsers.c \
        pipeline/converters.c \
        pipeline/pipeline.c \
        network/forwarder.c \
        network/session.c \
        network/zmq_publisher.c \
        network/zmq_forwarder.c \
        storage/binlog.c \
        storage/csv_log.c \
        storage/store.c \
        storage/tdms_core.c \
        storage/tdms_writer.c \
        monitor/watchdog.c

OBJS = $(SRCS:.c=.o)

all: $(TARGET)


$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ -lzmq -lpthread

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	find . -name '*.o' -delete
	rm -f $(TARGET)

.PHONY: all clean