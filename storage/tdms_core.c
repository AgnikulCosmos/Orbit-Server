#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include "tdms_core.h"
#include "../config/pipe_config.h"
#include "../config/server_config.h"

tdms_file_t g_tdms_files[256];
//long last_next_seg_offset_pos;  /* file position of the next_seg_offset field in the last segment */

/* ─────────────────────────────────────────
   HELPERS
───────────────────────────────────────── */
static void build_path(char *out, size_t outlen,
                        const char *name, uint16_t port)
{
    time_t now = time(NULL);
    struct tm *t = gmtime(&now);
    snprintf(out, outlen, "%s/%s_%u_%04d%02d%02d_%02d%02d%02d.tdms",
             TDMS_DIR, name, port,
             t->tm_year+1900, t->tm_mon+1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);
}

/* write little-endian primitives */
static void write_u8 (FILE *f, uint8_t  v) { fwrite(&v, 1, 1, f); }
static void write_u32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void write_u64(FILE *f, uint64_t v) { fwrite(&v, 8, 1, f); }
static void write_f32(FILE *f, float    v) { fwrite(&v, 4, 1, f); }

static void write_str(FILE *f, const char *s)
{
    uint32_t len = (uint32_t)strlen(s);
    write_u32(f, len);
    fwrite(s, 1, len, f);
}

static void write_obj_path(FILE *f, const char *group, const char *channel)
{
    char path[256];
    snprintf(path, sizeof(path), "/'%s'/'%s'", group, channel);
    write_str(f, path);
}

/* ─────────────────────────────────────────
   FILE HEADER — 28 bytes, written once
───────────────────────────────────────── */
static void write_file_header(tdms_file_t *tf)
{
    /* NI TDMS magic tag */
    fwrite(TDMS_TAG, 1, 4, tf->fp);

    uint32_t toc = TDMS_TOC_META | TDMS_TOC_NEW_OBJ;
    write_u32(tf->fp, toc);
    write_u32(tf->fp, TDMS_VERSION);

    /* next segment offset and raw data offset — 0 for now */
    write_u64(tf->fp, 0xFFFFFFFFFFFFFFFFULL);  /* unknown next segment */
    write_u64(tf->fp, 0);
}

/* ─────────────────────────────────────────
   METADATA SEGMENT
   Written once per file (or after rotation)
   Defines group name, channel names, data types
───────────────────────────────────────── */
// static void write_metadata_segment(tdms_file_t *tf)
// {
//     /* lead-in */
//     fwrite(TDMS_TAG, 1, 4, tf->fp);
//     uint32_t toc = TDMS_TOC_META | TDMS_TOC_NEW_OBJ | TDMS_TOC_RAW;
//     write_u32(tf->fp, toc);
//     write_u32(tf->fp, TDMS_VERSION);

//     /* placeholders for offsets — will seek back to fill */
//     long offset_pos = ftell(tf->fp);
//     write_u64(tf->fp, 0);   /* next segment offset */
//     write_u64(tf->fp, 0);   /* raw data offset */

//     long meta_start = ftell(tf->fp);

//     /* number of objects = channels */
//     write_u32(tf->fp, (uint32_t)tf->channel_count);

//     for (int i = 0; i < tf->channel_count; i++) {
//         write_obj_path(tf->fp, tf->group_name, tf->channels[i].name);

//         /* raw data index — describes data type */
//         write_u32(tf->fp, 0x00000014);          /* raw data index length */
//         write_u32(tf->fp, TDMS_TYPE_FLOAT32);   /* data type */
//         write_u32(tf->fp, 1);                    /* dimension */
//         write_u64(tf->fp, 1);                    /* number of values per chunk */

//         /* no properties */
//         write_u32(tf->fp, 0);
//     }

//     long meta_end = ftell(tf->fp);
//     uint64_t meta_len = (uint64_t)(meta_end - meta_start);

//     /* raw data size = 4 bytes (float32) per channel */
//     uint64_t raw_len = (uint64_t)(tf->channel_count * 4);

//     /* seek back and fill offsets */
//     fseek(tf->fp, offset_pos, SEEK_SET);
//     write_u64(tf->fp, meta_len + raw_len);  /* next segment offset */
//     write_u64(tf->fp, meta_len);            /* raw data offset */
//     fseek(tf->fp, 0, SEEK_END);

//     tf->bytes_written += (uint64_t)(meta_end - offset_pos);
// }

/* ─────────────────────────────────────────
   DATA SEGMENT
   Written every packet — one float per channel
───────────────────────────────────────── */

// static void write_metadata_segment(tdms_file_t *tf)
// {
//     fwrite(TDMS_TAG, 1, 4, tf->fp);
//     uint32_t toc = TDMS_TOC_META | TDMS_TOC_NEW_OBJ | TDMS_TOC_RAW;
//     write_u32(tf->fp, toc);
//     write_u32(tf->fp, TDMS_VERSION);

//     long offset_pos = ftell(tf->fp);   /* remember where the two offsets are */
//     write_u64(tf->fp, 0);              /* next segment offset — fill later   */
//     write_u64(tf->fp, 0);              /* raw data offset     — fill later   */

//     long meta_start = ftell(tf->fp);   /* metadata begins HERE, after lead-in */

//     write_u32(tf->fp, (uint32_t)tf->channel_count);

//     for (int i = 0; i < tf->channel_count; i++) {
//         write_obj_path(tf->fp, tf->group_name, tf->channels[i].name);
//         write_u32(tf->fp, 0x00000014);
//         write_u32(tf->fp, TDMS_TYPE_FLOAT32);
//         write_u32(tf->fp, 1);
//         write_u64(tf->fp, 1);
//         write_u32(tf->fp, 0);          /* no properties */
//     }

//     long meta_end = ftell(tf->fp);
//     uint64_t meta_len = (uint64_t)(meta_end - meta_start);
//     uint64_t raw_len  = (uint64_t)(tf->channel_count * 4);

//     /* seek back and fill the two offset fields */
//     fseek(tf->fp, offset_pos, SEEK_SET);
//     //write_u64(tf->fp, meta_len + raw_len);  /* next segment offset = meta + raw */
//     write_u64(tf->fp, 0xFFFFFFFFFFFFFFFFULL);
//     write_u64(tf->fp, meta_len);            /* raw data offset = just past meta  */
//     fseek(tf->fp, 0, SEEK_END);

//     /* write raw data for this first segment HERE */
//     for (int i = 0; i < tf->channel_count; i++)
//         write_f32(tf->fp, tf->channels[i].value);

//     tf->bytes_written += (uint64_t)(meta_end - offset_pos) + raw_len;
// }

static void write_metadata_segment(tdms_file_t *tf)
{
    fwrite(TDMS_TAG, 1, 4, tf->fp);
    uint32_t toc = TDMS_TOC_META | TDMS_TOC_NEW_OBJ | TDMS_TOC_RAW;
    write_u32(tf->fp, toc);
    write_u32(tf->fp, TDMS_VERSION);
    tf->last_next_seg_offset_pos = ftell(tf->fp);  /* points right at the next_seg_offset field */

    long offset_pos = ftell(tf->fp);
    write_u64(tf->fp, 0); // Placeholder: Next Segment
    write_u64(tf->fp, 0); // Placeholder: Raw Data

    long meta_start = ftell(tf->fp);
    write_u32(tf->fp, (uint32_t)tf->channel_count);

    for (int i = 0; i < tf->channel_count; i++) {
        write_obj_path(tf->fp, tf->group_name, tf->channels[i].name);
        write_u32(tf->fp, 0x14); 
        write_u32(tf->fp, TDMS_TYPE_FLOAT32);
        write_u32(tf->fp, 1);
        write_u64(tf->fp, 1);
        write_u32(tf->fp, 0); 
    }

    long meta_end = ftell(tf->fp);
    uint64_t meta_len = (uint64_t)(meta_end - meta_start);
    uint64_t raw_len = (uint64_t)(tf->channel_count * 4);

    // Patch the offsets
    fseek(tf->fp, offset_pos, SEEK_SET);
    write_u64(tf->fp, meta_len + raw_len); // Full segment length
    write_u64(tf->fp, meta_len);           // Data starts after metadata
    fseek(tf->fp, 0, SEEK_END);

    for (int i = 0; i < tf->channel_count; i++)
        write_f32(tf->fp, tf->channels[i].value);

    tf->bytes_written += (28 + meta_len + raw_len);
}

// static void write_data_segment(tdms_file_t *tf)
// {
//     fwrite(TDMS_TAG, 1, 4, tf->fp);

//     uint32_t toc = TDMS_TOC_RAW;   /* no metadata — reuse previous object list */
//     write_u32(tf->fp, toc);
//     write_u32(tf->fp, TDMS_VERSION);

//     uint64_t raw_len = (uint64_t)(tf->channel_count * 4);

//     write_u64(tf->fp, raw_len);    /* next segment offset */
//     //write_u64(tf->fp, 0xFFFFFFFFFFFFFFFFULL);
//     write_u64(tf->fp, 0);          /* raw data offset — starts right after lead-in */

//     for (int i = 0; i < tf->channel_count; i++)
//         write_f32(tf->fp, tf->channels[i].value);

//     tf->bytes_written += 28 + raw_len;
// }

static void write_data_segment(tdms_file_t *tf)
{
    uint64_t raw_len = (uint64_t)(tf->channel_count * 4);

    fwrite(TDMS_TAG, 1, 4, tf->fp);
    write_u32(tf->fp, TDMS_TOC_RAW); // TOC = 0x08
    write_u32(tf->fp, TDMS_VERSION);
    tf->last_next_seg_offset_pos = ftell(tf->fp);  /* points right at the next_seg_offset field */

    // FIX: Next Segment can be -1, but Raw Offset MUST be 0
    write_u64(tf->fp, raw_len); 
    write_u64(tf->fp, 0);       

    for (int i = 0; i < tf->channel_count; i++)
        write_f32(tf->fp, tf->channels[i].value);

    tf->bytes_written += (28 + raw_len);
}

// patching last argument (for segmentation problem)
// static void patch_last_segment(tdms_file_t *tf)
// {
//     uint64_t raw_len = (uint64_t)(tf->channel_count * 4);
//     /* 12 = tag(4) + toc(4) + version(4), then next_offset field starts */
//     long patch_pos = (long)ftell(tf->fp) - (long)raw_len - 28 + 12;
//     fseek(tf->fp, patch_pos, SEEK_SET);
//     write_u64(tf->fp, 0xFFFFFFFFFFFFFFFFULL);
//     fseek(tf->fp, 0, SEEK_END);
// }
// static void patch_last_segment(tdms_file_t *tf)
// {
//     uint64_t raw_len = (uint64_t)(tf->channel_count * 4);
//     long eof_pos = (long)ftell(tf->fp);
//     long patch_pos = eof_pos - (long)raw_len - 28 + 12;
//     printf("[tdms] patch_last_segment: eof=%ld raw_len=%llu patch_pos=%ld\n",
//            eof_pos, (unsigned long long)raw_len, patch_pos);
//     fseek(tf->fp, patch_pos, SEEK_SET);
//     write_u64(tf->fp, 0xFFFFFFFFFFFFFFFFULL);
//     fseek(tf->fp, 0, SEEK_END);
// }
static void patch_last_segment(tdms_file_t *tf)
{
    fseek(tf->fp, tf->last_next_seg_offset_pos, SEEK_SET);
    write_u64(tf->fp, 0xFFFFFFFFFFFFFFFFULL);
    fseek(tf->fp, 0, SEEK_END);
}
/* ─────────────────────────────────────────
   ROTATION
───────────────────────────────────────── */
static void tdms_rotate(tdms_file_t *tf)
{
    fflush(tf->fp);
    patch_last_segment(tf);
    fclose(tf->fp);

    build_path(tf->path, sizeof(tf->path), tf->pipe_name, tf->src_port);
    tf->fp = fopen(tf->path, "w+b");
    if (!tf->fp) {
        fprintf(stderr, "[tdms] rotate failed %s: %s\n",
                tf->path, strerror(errno));
        return;
    }

    tf->metadata_written = 0;
    tf->bytes_written    = 0;
    tf->packets_written  = 0;
    tf->last_next_seg_offset_pos = 0;

    printf("[tdms] %s rotated → %s\n", tf->pipe_name, tf->path);
}


/* ─────────────────────────────────────────
   FIND CHANNEL — O(n) fine for ≤64 channels
───────────────────────────────────────── */
static tdms_channel_t *find_or_create_channel(tdms_file_t *tf,
                                               const char *name)
{
    for (int i = 0; i < tf->channel_count; i++)
        if (strcmp(tf->channels[i].name, name) == 0)
            return &tf->channels[i];

    if (tf->channel_count >= TDMS_MAX_CHANNELS) {
        fprintf(stderr, "[tdms] max channels reached for %s\n", tf->pipe_name);
        return NULL;
    }

    tdms_channel_t *ch = &tf->channels[tf->channel_count++];
    strncpy(ch->name, name, sizeof(ch->name) - 1);
    ch->value     = 0.0f;
    ch->has_value = 0;
    return ch;
}

/* ─────────────────────────────────────────
   PUBLIC API
───────────────────────────────────────── */
int tdms_init_all(void)
{   printf("tdms init called");
    mkdir(TDMS_DIR, 0755);
    memset(g_tdms_files, 0, sizeof(g_tdms_files));

    for (int i = 0; i < g_pipe_count; i++) {
        tdms_file_t *tf = &g_tdms_files[i];
        tf->pipe_name = g_pipes[i].name;
        tf->src_port  = g_pipes[i].src_port;

        strncpy(tf->group_name, g_pipes[i].name, sizeof(tf->group_name) - 1);
        build_path(tf->path, sizeof(tf->path),
                   g_pipes[i].name, g_pipes[i].src_port);

        tf->fp = fopen(tf->path, "w+b");
        if (!tf->fp) {
            fprintf(stderr, "[tdms] open failed %s: %s\n",
                    tf->path, strerror(errno));
            return -1;
        }

        printf("[tdms] %s → %s\n", tf->pipe_name, tf->path);
    }
    return 0;
}

void tdms_close_all(void)
{
    for (int i = 0; i < g_pipe_count; i++) {
        tdms_file_t *tf = &g_tdms_files[i];
        if (tf->fp) {
            fflush(tf->fp);
            patch_last_segment(tf);
            fclose(tf->fp);
            tf->fp = NULL;
        }
    }
}

tdms_file_t *tdms_find_file(pipe_config_t *cfg)
{
    for (int i = 0; i < g_pipe_count; i++)
        if (g_pipes[i].src_port == cfg->src_port)
            return &g_tdms_files[i];
    return NULL;
}

void tdms_write_channel(tdms_file_t *f, const char *ch_name, float value)
{
    if (!f || !f->fp || !ch_name) return;

    tdms_channel_t *ch = find_or_create_channel(f, ch_name);
    if (!ch) return;

    ch->value     = value;
    ch->has_value = 1;
}

// void tdms_commit(tdms_file_t *f)
//  {
// //     if (!f || !f->fp) return;

// //     /* write metadata once on first packet */
// //     if (!f->metadata_written) {
// //         write_metadata_segment(f);
// //         f->metadata_written = 1;
// //     }

// if (!f || !f->fp) return;

//     if (!f->metadata_written) {
//         // ❌ Remove any write_file_header() call if present
//         write_metadata_segment(f);
//         f->metadata_written = 1;
//     }

//     write_data_segment(f);

//     write_data_segment(f);
//     f->packets_written++;

//     /* reset channel flags */
//     for (int i = 0; i < f->channel_count; i++)
//         f->channels[i].has_value = 0;

//     /* flush every TDMS_FLUSH_EVERY packets */
//     if ((f->packets_written % TDMS_FLUSH_EVERY) == 0)
//         fflush(f->fp);

//     /* rotate if size exceeded */
//     if (f->bytes_written >= (uint64_t)TDMS_MAX_SIZE_MB * 1024 * 1024)
//         tdms_rotate(f);
// }

// void tdms_commit(tdms_file_t *f)
// {
//     if (!f || !f->fp) return;

//     if (!f->metadata_written) {
//         write_metadata_segment(f);
//         f->metadata_written = 1;
//     } else {
//         write_data_segment(f);   /* metadata segment already wrote first sample */
//     }

//     f->packets_written++;

//     for (int i = 0; i < f->channel_count; i++)
//         f->channels[i].has_value = 0;

//     if ((f->packets_written % TDMS_FLUSH_EVERY) == 0)
//         fflush(f->fp);

//     if (f->bytes_written >= (uint64_t)TDMS_MAX_SIZE_MB * 1024 * 1024)
//         tdms_rotate(f);
// }
void tdms_commit(tdms_file_t *f)
{
    if (!f || !f->fp) return;

    if (!f->metadata_written) {
        /* This writes the Schema AND the first sample */
        write_metadata_segment(f);
        f->metadata_written = 1;
    } else {
        /* This writes only the 28-byte lead-in + binary floats */
        write_data_segment(f);
    }

    f->packets_written++;

    /* Clear 'has_value' flags for next packet gathering */
    for (int i = 0; i < f->channel_count; i++) {
        f->channels[i].has_value = 0;
    }

    /* Flush to disk periodically */
    if ((f->packets_written % TDMS_FLUSH_EVERY) == 0) {
        fflush(f->fp);
    }

    /* Rotate file if max size reached */
    if (f->bytes_written >= (uint64_t)TDMS_MAX_SIZE_MB * 1024 * 1024) {
        tdms_rotate(f);
    }
}


void tdms_print_stats(void)
{
    for (int i = 0; i < g_pipe_count; i++) {
        tdms_file_t *tf = &g_tdms_files[i];
        printf("[tdms] %-20s packets=%u bytes=%llu channels=%d\n",
               tf->pipe_name, tf->packets_written,
               (unsigned long long)tf->bytes_written,
               tf->channel_count);
    }
}