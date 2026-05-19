/*
 * test_tdms_core.c
 * ----------------
 * Unit tests for tdms_core primitives:
 *   - file creation and init
 *   - channel registration logic
 *   - commit behaviour (metadata flag, packet count, byte count)
 *   - flush and rotation triggers
 *   - NULL safety
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/stat.h>
#include <math.h>

#include "helpers/mock_pipes.h"
#include "helpers/mock_packets.h"
#include "../storage/tdms_core.h"

/* shared framework symbols from test_main.c */
extern int g_tests_run;
extern int g_tests_passed;
extern int g_tests_failed;
extern void test_setup(void);
extern void test_teardown(void);

#define TEST_ASSERT(cond)                                                    \
    do {                                                                     \
        g_tests_run++;                                                       \
        if (cond) { g_tests_passed++;                                        \
            printf("  [PASS] %s\n", #cond); }                               \
        else { g_tests_failed++;                                             \
            printf("  [FAIL] %s  (line %d)\n", #cond, __LINE__); }         \
    } while (0)

#define TEST_ASSERT_MSG(cond, msg)                                           \
    do {                                                                     \
        g_tests_run++;                                                       \
        if (cond) { g_tests_passed++; printf("  [PASS] %s\n", msg); }      \
        else { g_tests_failed++; printf("  [FAIL] %s  (line %d)\n", msg, __LINE__); } \
    } while (0)

/* ─────────────────────────────────────────
   HELPER: does file exist on disk?
───────────────────────────────────────── */
static int file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

static long file_size(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    return (long)st.st_size;
}

/* ─────────────────────────────────────────
   TEST GROUP 1 — Initialisation
───────────────────────────────────────── */
static void test_init_creates_files(void)
{
    printf("\n-- Init: file creation --\n");
    test_setup();

    for (int i = 0; i < g_pipe_count; i++) {
        TEST_ASSERT_MSG(file_exists(g_tdms_files[i].path),
                        g_tdms_files[i].path);
        TEST_ASSERT(g_tdms_files[i].fp != NULL);
        TEST_ASSERT(g_tdms_files[i].src_port == g_pipes[i].src_port);
    }

    test_teardown();
}

static void test_init_state_is_clean(void)
{
    printf("\n-- Init: initial state --\n");
    test_setup();

    for (int i = 0; i < g_pipe_count; i++) {
        tdms_file_t *f = &g_tdms_files[i];
        TEST_ASSERT(f->metadata_written == 0);
        TEST_ASSERT(f->packets_written  == 0);
        TEST_ASSERT(f->bytes_written    == 0);
        TEST_ASSERT(f->channel_count    == 0);
    }

    test_teardown();
}

/* ─────────────────────────────────────────
   TEST GROUP 2 — Channel registration
───────────────────────────────────────── */
static void test_channel_new_increments_count(void)
{
    printf("\n-- Channel: new channel increments count --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];

    tdms_write_channel(f, "ch_a", 1.0f);
    TEST_ASSERT(f->channel_count == 1);

    tdms_write_channel(f, "ch_b", 2.0f);
    TEST_ASSERT(f->channel_count == 2);

    tdms_write_channel(f, "ch_c", 3.0f);
    TEST_ASSERT(f->channel_count == 3);

    test_teardown();
}

static void test_channel_duplicate_updates_value(void)
{
    printf("\n-- Channel: duplicate name updates value, count unchanged --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];

    tdms_write_channel(f, "ch_x", 1.0f);
    TEST_ASSERT(f->channel_count == 1);

    tdms_write_channel(f, "ch_x", 99.0f);   /* same name */
    TEST_ASSERT(f->channel_count == 1);      /* must not grow */
    TEST_ASSERT(f->channels[0].value == 99.0f);

    test_teardown();
}

static void test_channel_max_limit_not_exceeded(void)
{
    printf("\n-- Channel: max limit capped at TDMS_MAX_CHANNELS --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];
    char name[32];

    for (int i = 0; i < TDMS_MAX_CHANNELS + 20; i++) {
        snprintf(name, sizeof(name), "overflow_ch_%d", i);
        tdms_write_channel(f, name, (float)i);
    }

    TEST_ASSERT(f->channel_count == TDMS_MAX_CHANNELS);

    test_teardown();
}

static void test_channel_null_name_no_crash(void)
{
    printf("\n-- Channel: NULL name does not crash --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];
    tdms_write_channel(f, NULL, 1.0f);   /* must return safely */
    TEST_ASSERT(f->channel_count == 0);  /* nothing registered */

    test_teardown();
}

static void test_channel_null_file_no_crash(void)
{
    printf("\n-- Channel: NULL file pointer does not crash --\n");
    test_setup();

    tdms_write_channel(NULL, "ch", 1.0f);  /* must not segfault */
    TEST_ASSERT_MSG(1, "NULL file survived");

    test_teardown();
}

/* ─────────────────────────────────────────
   TEST GROUP 3 — Commit behaviour
───────────────────────────────────────── */
static void test_commit_sets_metadata_flag(void)
{
    printf("\n-- Commit: metadata flag set after first commit --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];
    TEST_ASSERT(f->metadata_written == 0);

    tdms_write_channel(f, "ch1", 1.0f);
    tdms_commit(f);

    TEST_ASSERT(f->metadata_written == 1);

    test_teardown();
}

static void test_commit_metadata_not_rewritten(void)
{
    printf("\n-- Commit: metadata flag stays 1 on subsequent commits --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];

    tdms_write_channel(f, "ch1", 1.0f);
    tdms_commit(f);   /* first */
    tdms_write_channel(f, "ch1", 2.0f);
    tdms_commit(f);   /* second */

    TEST_ASSERT(f->metadata_written == 1);
    TEST_ASSERT(f->packets_written  == 2);

    test_teardown();
}

static void test_commit_increments_packet_count(void)
{
    printf("\n-- Commit: packet counter increments correctly --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];

    for (int i = 1; i <= 5; i++) {
        tdms_write_channel(f, "ch1", (float)i);
        tdms_commit(f);
        TEST_ASSERT(f->packets_written == (uint32_t)i);
    }

    test_teardown();
}

static void test_commit_bytes_written_increases(void)
{
    printf("\n-- Commit: bytes_written increases after each commit --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];
    uint64_t prev = 0;

    for (int i = 0; i < 5; i++) {
        tdms_write_channel(f, "ch1", (float)i);
        tdms_commit(f);
        TEST_ASSERT(f->bytes_written > prev);
        prev = f->bytes_written;
    }

    test_teardown();
}

static void test_commit_resets_has_value_flags(void)
{
    printf("\n-- Commit: has_value flags reset after commit --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];

    tdms_write_channel(f, "ch1", 1.0f);
    tdms_write_channel(f, "ch2", 2.0f);

    /* flags should be set before commit */
    TEST_ASSERT(f->channels[0].has_value == 1);
    TEST_ASSERT(f->channels[1].has_value == 1);

    tdms_commit(f);

    /* flags must be cleared after commit */
    TEST_ASSERT(f->channels[0].has_value == 0);
    TEST_ASSERT(f->channels[1].has_value == 0);

    test_teardown();
}

static void test_commit_file_size_grows_on_disk(void)
{
    printf("\n-- Commit: file grows on disk after flush boundary --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];

    /* write enough packets to cross the flush boundary */
    for (int i = 0; i < TDMS_FLUSH_EVERY + 1; i++) {
        tdms_write_channel(f, "ch1", (float)i);
        tdms_commit(f);
    }

    /* close so OS flushes buffers before stat */
    fflush(f->fp);
    long sz = file_size(f->path);
    TEST_ASSERT(sz > 0);

    test_teardown();
}

static void test_commit_null_file_no_crash(void)
{
    printf("\n-- Commit: NULL file pointer does not crash --\n");
    test_setup();

    tdms_commit(NULL);
    TEST_ASSERT_MSG(1, "NULL commit survived");

    test_teardown();
}

/* ─────────────────────────────────────────
   TEST GROUP 4 — tdms_find_file
───────────────────────────────────────── */
static void test_find_file_returns_correct_entry(void)
{
    printf("\n-- find_file: returns correct entry for known port --\n");
    test_setup();

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_IMU]);
    TEST_ASSERT(f != NULL);
    TEST_ASSERT(f->src_port == g_pipes[PIPE_IDX_IMU].src_port);

    test_teardown();
}

static void test_find_file_returns_null_for_unknown_port(void)
{
    printf("\n-- find_file: returns NULL for unknown port --\n");
    test_setup();

    pipe_config_t fake;
    memset(&fake, 0, sizeof(fake));
    fake.src_port = 0xFFFF;   /* port that does not exist */

    tdms_file_t *f = tdms_find_file(&fake);
    TEST_ASSERT(f == NULL);

    test_teardown();
}

/* ─────────────────────────────────────────
   TEST GROUP 5 — Binary file header validation
───────────────────────────────────────── */
static void test_file_starts_with_tdms_tag(void)
{
    printf("\n-- Binary: file starts with TDSm magic tag --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];
    tdms_write_channel(f, "ch1", 1.0f);
    tdms_commit(f);
    fflush(f->fp);

    FILE *fp = fopen(f->path, "rb");
    TEST_ASSERT(fp != NULL);

    char tag[4] = {0};
    fread(tag, 1, 4, fp);
    fclose(fp);

    TEST_ASSERT(memcmp(tag, "TDSm", 4) == 0);

    test_teardown();
}

static void test_file_contains_written_float_value(void)
{
    printf("\n-- Binary: raw float value appears in file --\n");
    test_setup();

    tdms_file_t *f = &g_tdms_files[PIPE_IDX_IMU];
    float expected = 3.14f;
    tdms_write_channel(f, "ch1", expected);
    tdms_commit(f);
    fflush(f->fp);

    FILE *fp = fopen(f->path, "rb");
    TEST_ASSERT(fp != NULL);

    /* scan entire file for the float pattern */
    float val;
    int   found = 0;
    while (fread(&val, sizeof(float), 1, fp) == 1) {
        if (fabsf(val - expected) < 1e-5f) { found = 1; break; }
    }
    fclose(fp);

    TEST_ASSERT_MSG(found, "float 3.14 found in binary file");

    test_teardown();
}

/* ─────────────────────────────────────────
   ENTRY POINT called from test_main.c
───────────────────────────────────────── */
void run_core_tests(void)
{
    /* init */
    test_init_creates_files();
    test_init_state_is_clean();

    /* channel registration */
    test_channel_new_increments_count();
    test_channel_duplicate_updates_value();
    test_channel_max_limit_not_exceeded();
    test_channel_null_name_no_crash();
    test_channel_null_file_no_crash();

    /* commit */
    test_commit_sets_metadata_flag();
    test_commit_metadata_not_rewritten();
    test_commit_increments_packet_count();
    test_commit_bytes_written_increases();
    test_commit_resets_has_value_flags();
    test_commit_file_size_grows_on_disk();
    test_commit_null_file_no_crash();

    /* find_file */
    test_find_file_returns_correct_entry();
    test_find_file_returns_null_for_unknown_port();

    /* binary validation */
    test_file_starts_with_tdms_tag();
    test_file_contains_written_float_value();
}