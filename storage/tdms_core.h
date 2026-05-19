#ifndef TDMS_CORE_H
#define TDMS_CORE_H

/* ... inside tdms_core.h ... */

#define TDMS_VERSION            4713
#define TDMS_TAG                "TDSm"

#ifndef TDMS_DIR
#define TDMS_DIR                "./logs"
#endif

#define TDMS_MAX_CHANNELS       64
/* ... rest of the file ... */

#include <stdint.h>
#include <stdio.h>
#include "../config/pipe_config.h"
#include "../config/server_config.h"

#define TDMS_VERSION            4713
#define TDMS_TAG                "TDSm"
#define TDMS_MAX_CHANNELS       64
#define TDMS_FLUSH_EVERY        100
#define TDMS_MAX_SIZE_MB        1024
#define TDMS_DIR                "./logs"

#define TDMS_TOC_META           0x00000002
#define TDMS_TOC_NEW_OBJ        0x00000004
#define TDMS_TOC_RAW            0x00000008

#define TDMS_TYPE_FLOAT32       0x00000009
#define TDMS_TYPE_VOID          0x00000000
#define TDMS_RAW_INDEX_NO_DATA  0xFFFFFFFF

typedef struct {
    char    name[64];
    float   value;
    uint8_t has_value;
} tdms_channel_t;



typedef struct {
    FILE            *fp;
    char             path[256];
    char             group_name[64];
    const char      *pipe_name;
    uint16_t         src_port;
    tdms_channel_t   channels[TDMS_MAX_CHANNELS];
    int              channel_count;
    uint8_t          metadata_written;
    uint64_t         bytes_written;
    uint32_t         packets_written;
    long             last_next_seg_offset_pos;
} tdms_file_t;

int          tdms_init_all(void);
void         tdms_close_all(void);
tdms_file_t *tdms_find_file(pipe_config_t *cfg);
void         tdms_write_channel(tdms_file_t *f, const char *ch_name, float value);
void         tdms_commit(tdms_file_t *f);
void         tdms_print_stats(void);

extern tdms_file_t g_tdms_files[256];

#endif