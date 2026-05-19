/*
 * test_tdms_writer.c
 * ------------------
 * Tests for every tdms_write_XXX function in tdms_writer.c.
 *
 * For each writer we verify:
 *   1. Correct channel count after the call
 *   2. Spot-check that specific field values landed on the right channel
 *   3. NULL job / NULL raw safety
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "helpers/mock_pipes.h"
#include "helpers/mock_packets.h"
#include "../storage/tdms_core.h"
#include "../storage/tdms_writer.h"

/* shared framework symbols */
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
   HELPER: find channel value by name
   Returns NAN if not found.
───────────────────────────────────────── */
static float get_channel_value(tdms_file_t *f, const char *name)
{
    for (int i = 0; i < f->channel_count; i++)
        if (strcmp(f->channels[i].name, name) == 0)
            return f->channels[i].value;
    return NAN;
}

static int channel_exists(tdms_file_t *f, const char *name)
{
    for (int i = 0; i < f->channel_count; i++)
        if (strcmp(f->channels[i].name, name) == 0)
            return 1;
    return 0;
}

/* ─────────────────────────────────────────
   IMU WRITER TESTS
───────────────────────────────────────── */
static void test_imu_channel_count(void)
{
    printf("\n-- IMU: channel count = 26 (2 fixed + 12*2) --\n");
    test_setup();

    imu_ipc_t    pkt = make_mock_imu();
    packet_job_t job = make_job(PIPE_IDX_IMU, &pkt, sizeof(pkt));
    tdms_write_imu(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_IMU]);
    TEST_ASSERT(f->channel_count == 26);

    test_teardown();
}

static void test_imu_field_values(void)
{
    printf("\n-- IMU: field values match mock packet --\n");
    test_setup();

    imu_ipc_t    pkt = make_mock_imu();
    packet_job_t job = make_job(PIPE_IDX_IMU, &pkt, sizeof(pkt));
    tdms_write_imu(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_IMU]);

    TEST_ASSERT(get_channel_value(f, "ph")          == (float)0xAB);
    TEST_ASSERT(get_channel_value(f, "timestamp")   == 1000.0f);
    /* body[0].pdata = 0*10 = 0 */
    TEST_ASSERT(get_channel_value(f, "body0_pdata") == 0.0f);
    /* body[1].pdata = 1*10 = 10 */
    TEST_ASSERT(get_channel_value(f, "body1_pdata") == 10.0f);
    /* body[11].pdata = 11*10 = 110 */
    TEST_ASSERT(get_channel_value(f, "body11_pdata") == 110.0f);

    test_teardown();
}

static void test_imu_null_safety(void)
{
    printf("\n-- IMU: NULL safety --\n");
    test_setup();

    tdms_write_imu(NULL);
    TEST_ASSERT_MSG(1, "NULL job survived");

    packet_job_t job = make_job(PIPE_IDX_IMU, NULL, 0);
    tdms_write_imu(&job);
    TEST_ASSERT_MSG(1, "NULL raw survived");

    test_teardown();
}

/* ─────────────────────────────────────────
   NAVIGATION WRITER TESTS
───────────────────────────────────────── */
static void test_navigation_channel_count(void)
{
    printf("\n-- Navigation: channel count = 28 (2 fixed + 13*2) --\n");
    test_setup();

    navigation_ipc_t pkt = make_mock_navigation();
    packet_job_t     job = make_job(PIPE_IDX_NAVIGATION, &pkt, sizeof(pkt));
    tdms_write_navigation(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_NAVIGATION]);
    TEST_ASSERT(f->channel_count == 28);

    test_teardown();
}

static void test_navigation_field_values(void)
{
    printf("\n-- Navigation: field values match mock packet --\n");
    test_setup();

    navigation_ipc_t pkt = make_mock_navigation();
    packet_job_t     job = make_job(PIPE_IDX_NAVIGATION, &pkt, sizeof(pkt));
    tdms_write_navigation(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_NAVIGATION]);
    TEST_ASSERT(get_channel_value(f, "ph")           == (float)0xAB);
    TEST_ASSERT(get_channel_value(f, "timestamp")    == 1000.0f);
    TEST_ASSERT(get_channel_value(f, "body12_pdata") == 120.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   CONTROL WRITER TESTS
───────────────────────────────────────── */
static void test_control_channel_count(void)
{
    printf("\n-- Control: channel count = 5 --\n");
    test_setup();

    control_ipc_t pkt = make_mock_control();
    packet_job_t  job = make_job(PIPE_IDX_CONTROL, &pkt, sizeof(pkt));
    tdms_write_control(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_CONTROL]);
    TEST_ASSERT(f->channel_count == 5);

    test_teardown();
}

static void test_control_field_values(void)
{
    printf("\n-- Control: field values match mock packet --\n");
    test_setup();

    control_ipc_t pkt = make_mock_control();
    packet_job_t  job = make_job(PIPE_IDX_CONTROL, &pkt, sizeof(pkt));
    tdms_write_control(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_CONTROL]);
    TEST_ASSERT(get_channel_value(f, "pitch_data") == 100.0f);
    TEST_ASSERT(get_channel_value(f, "yaw_data")   == 200.0f);
    TEST_ASSERT(get_channel_value(f, "rcs_cmd")    == 300.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   GUIDANCE WRITER TESTS
───────────────────────────────────────── */
static void test_guidance_channel_count(void)
{
    printf("\n-- Guidance: channel count = 16 (2 fixed + 7*2) --\n");
    test_setup();

    guidance_ipc_t pkt = make_mock_guidance();
    packet_job_t   job = make_job(PIPE_IDX_GUIDANCE, &pkt, sizeof(pkt));
    tdms_write_guidance(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_GUIDANCE]);
    TEST_ASSERT(f->channel_count == 16);

    test_teardown();
}

/* ─────────────────────────────────────────
   GNSS WRITER TESTS
───────────────────────────────────────── */
static void test_gnss_channel_count(void)
{
    printf("\n-- GNSS: channel count = 41 (5 fixed + 3+2+4+2+25) --\n");
    test_setup();

    gnss_ipc_t   pkt = make_mock_gnss();
    packet_job_t job = make_job(PIPE_IDX_GNSS, &pkt, sizeof(pkt));
    tdms_write_gnss(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_GNSS]);
    TEST_ASSERT(f->channel_count == 41);

    test_teardown();
}

static void test_gnss_fixed_field_values(void)
{
    printf("\n-- GNSS: fixed field values match mock packet --\n");
    test_setup();

    gnss_ipc_t   pkt = make_mock_gnss();
    packet_job_t job = make_job(PIPE_IDX_GNSS, &pkt, sizeof(pkt));
    tdms_write_gnss(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_GNSS]);
    TEST_ASSERT(get_channel_value(f, "GGA_indicator")  == 10.0f);
    TEST_ASSERT(get_channel_value(f, "GGA_altitude")   == 500.0f);
    TEST_ASSERT(get_channel_value(f, "GGA_separation") == 20.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   FAULT WRITER TESTS
───────────────────────────────────────── */
static void test_fault_channel_count(void)
{
    printf("\n-- Fault: channel count = 5 --\n");
    test_setup();

    fault_ipc_t  pkt = make_mock_fault();
    packet_job_t job = make_job(PIPE_IDX_FAULT, &pkt, sizeof(pkt));
    tdms_write_fault(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_FAULT]);
    TEST_ASSERT(f->channel_count == 5);

    test_teardown();
}

static void test_fault_field_values(void)
{
    printf("\n-- Fault: field values match mock packet --\n");
    test_setup();

    fault_ipc_t  pkt = make_mock_fault();
    packet_job_t job = make_job(PIPE_IDX_FAULT, &pkt, sizeof(pkt));
    tdms_write_fault(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_FAULT]);
    TEST_ASSERT(get_channel_value(f, "fault_status") == 1.0f);
    TEST_ASSERT(get_channel_value(f, "status")       == 99.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   HEALTH WRITER TESTS
───────────────────────────────────────── */
static void test_health_channel_count(void)
{
    printf("\n-- Health: channel count = 5 (2 fixed + 3 bodies) --\n");
    test_setup();

    health_ipc_t pkt = make_mock_health();
    packet_job_t job = make_job(PIPE_IDX_HEALTH, &pkt, sizeof(pkt));
    tdms_write_health(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_HEALTH]);
    TEST_ASSERT(f->channel_count == 5);

    test_teardown();
}

/* ─────────────────────────────────────────
   GIMBAL WRITER TESTS
───────────────────────────────────────── */
static void test_gimbal_channel_count(void)
{
    printf("\n-- Gimbal: channel count = 12 --\n");
    test_setup();

    gimbal_ipc_t pkt = make_mock_gimbal();
    packet_job_t job = make_job(PIPE_IDX_GIMBAL, &pkt, sizeof(pkt));
    tdms_write_gimbal(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_GIMBAL]);
    TEST_ASSERT(f->channel_count == 12);

    test_teardown();
}

static void test_gimbal_field_values(void)
{
    printf("\n-- Gimbal: field values match mock packet --\n");
    test_setup();

    gimbal_ipc_t pkt = make_mock_gimbal();
    packet_job_t job = make_job(PIPE_IDX_GIMBAL, &pkt, sizeof(pkt));
    tdms_write_gimbal(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_GIMBAL]);
    TEST_ASSERT(get_channel_value(f, "pitch_gimbal_stroke_length")   == 10.0f);
    TEST_ASSERT(get_channel_value(f, "yaw_gimbal_stroke_length")     == 20.0f);
    TEST_ASSERT(get_channel_value(f, "pitch_gimbal_stroke_feedback") == 11.0f);
    TEST_ASSERT(get_channel_value(f, "yaw_gimbal_stroke_feedback")   == 21.0f);
    TEST_ASSERT(get_channel_value(f, "pitch_gimbal_temperature")     == 30.0f);
    TEST_ASSERT(get_channel_value(f, "yaw_gimbal_temperature")       == 31.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   EC FAULT WRITER TESTS
───────────────────────────────────────── */
static void test_ecfault_channel_count(void)
{
    printf("\n-- EC Fault: channel count = 3 --\n");
    test_setup();

    ec_fault_ipc_t pkt = make_mock_ecfault();
    packet_job_t   job = make_job(PIPE_IDX_ECFAULT, &pkt, sizeof(pkt));
    tdms_write_ecfault(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_ECFAULT]);
    TEST_ASSERT(f->channel_count == 3);

    test_teardown();
}

static void test_ecfault_field_values(void)
{
    printf("\n-- EC Fault: field values match mock packet --\n");
    test_setup();

    ec_fault_ipc_t pkt = make_mock_ecfault();
    packet_job_t   job = make_job(PIPE_IDX_ECFAULT, &pkt, sizeof(pkt));
    tdms_write_ecfault(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_ECFAULT]);
    TEST_ASSERT(get_channel_value(f, "fault_id")                  == 7.0f);
    TEST_ASSERT(get_channel_value(f, "engine_computer_status_ID") == 42.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   MOTOR WRITER TESTS
───────────────────────────────────────── */
static void test_motor_channel_count(void)
{
    printf("\n-- Motor: channel count = 12 --\n");
    test_setup();

    motor_ipc_t  pkt = make_mock_motor();
    packet_job_t job = make_job(PIPE_IDX_MOTOR, &pkt, sizeof(pkt));
    tdms_write_motor(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_MOTOR]);
    TEST_ASSERT(f->channel_count == 12);

    test_teardown();
}

static void test_motor_field_values(void)
{
    printf("\n-- Motor: field values match mock packet --\n");
    test_setup();

    motor_ipc_t  pkt = make_mock_motor();
    packet_job_t job = make_job(PIPE_IDX_MOTOR, &pkt, sizeof(pkt));
    tdms_write_motor(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_MOTOR]);
    TEST_ASSERT(get_channel_value(f, "motor_run_ack")  == 1.0f);
    TEST_ASSERT(get_channel_value(f, "run_duty_ratio") == 50.0f);
    TEST_ASSERT(get_channel_value(f, "gspeed_gui")     == 100.0f);
    TEST_ASSERT(get_channel_value(f, "m_state")        == 3.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   SPI WRITER TESTS
───────────────────────────────────────── */
static void test_spi_channel_count(void)
{
    printf("\n-- SPI: channel count = 17 (1 fixed + 8*2) --\n");
    test_setup();

    spi_ipc_t    pkt = make_mock_spi();
    packet_job_t job = make_job(PIPE_IDX_SPI, &pkt, sizeof(pkt));
    tdms_write_spi(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_SPI]);
    TEST_ASSERT(f->channel_count == 17);

    test_teardown();
}

static void test_spi_body_values(void)
{
    printf("\n-- SPI: body data values match mock packet --\n");
    test_setup();

    spi_ipc_t    pkt = make_mock_spi();
    packet_job_t job = make_job(PIPE_IDX_SPI, &pkt, sizeof(pkt));
    tdms_write_spi(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_SPI]);
    /* body[0].data = 0*5 = 0 */
    TEST_ASSERT(get_channel_value(f, "body0_data") == 0.0f);
    /* body[1].data = 1*5 = 5 */
    TEST_ASSERT(get_channel_value(f, "body1_data") == 5.0f);
    /* body[7].data = 7*5 = 35 */
    TEST_ASSERT(get_channel_value(f, "body7_data") == 35.0f);

    test_teardown();
}

/* ─────────────────────────────────────────
   SEQUENCER WRITER TESTS
───────────────────────────────────────── */
static void test_sequencer_channel_count(void)
{
    printf("\n-- Sequencer: channel count = 12 + MAX_ENGINE_IDS (%d) --\n",
           MAX_ENGINE_IDS);
    test_setup();

    sequencer_ipc_t pkt = make_mock_sequencer();
    packet_job_t    job = make_job(PIPE_IDX_SEQUENCER, &pkt, sizeof(pkt));
    tdms_write_sequencer(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_SEQUENCER]);
    TEST_ASSERT(f->channel_count == 12 + MAX_ENGINE_IDS);

    test_teardown();
}

static void test_sequencer_field_values(void)
{
    printf("\n-- Sequencer: field values match mock packet --\n");
    test_setup();

    sequencer_ipc_t pkt = make_mock_sequencer();
    packet_job_t    job = make_job(PIPE_IDX_SEQUENCER, &pkt, sizeof(pkt));
    tdms_write_sequencer(&job);

    tdms_file_t *f = tdms_find_file(&g_pipes[PIPE_IDX_SEQUENCER]);
    TEST_ASSERT(get_channel_value(f, "phase_id")    == 1.0f);
    TEST_ASSERT(get_channel_value(f, "cmd_source")  == 2.0f);
    TEST_ASSERT(get_channel_value(f, "module")      == 7.0f);
    TEST_ASSERT(get_channel_value(f, "engine_count")== (float)MAX_ENGINE_IDS);

    char name[32];
    snprintf(name, sizeof(name), "engine_id_%d", 0);
    TEST_ASSERT(get_channel_value(f, name) == 1.0f);
    snprintf(name, sizeof(name), "engine_id_%d", MAX_ENGINE_IDS - 1);
    TEST_ASSERT(get_channel_value(f, name) == (float)MAX_ENGINE_IDS);

    test_teardown();
}

/* ─────────────────────────────────────────
   CROSS-WRITER ISOLATION TEST
   Verifies each writer writes to its own file
   and not into a neighbour's file.
───────────────────────────────────────── */
static void test_writers_isolated_per_pipe(void)
{
    printf("\n-- Cross-writer: each writer only affects its own file --\n");
    test_setup();

    imu_ipc_t    imu_pkt  = make_mock_imu();
    control_ipc_t ctl_pkt = make_mock_control();

    packet_job_t imu_job = make_job(PIPE_IDX_IMU,     &imu_pkt, sizeof(imu_pkt));
    packet_job_t ctl_job = make_job(PIPE_IDX_CONTROL, &ctl_pkt, sizeof(ctl_pkt));

    tdms_write_imu(&imu_job);
    tdms_write_control(&ctl_job);

    tdms_file_t *f_imu = tdms_find_file(&g_pipes[PIPE_IDX_IMU]);
    tdms_file_t *f_ctl = tdms_find_file(&g_pipes[PIPE_IDX_CONTROL]);

    /* IMU file must not have control channels */
    TEST_ASSERT(!channel_exists(f_imu, "pitch_data"));
    TEST_ASSERT(!channel_exists(f_imu, "rcs_cmd"));

    /* control file must not have IMU channels */
    TEST_ASSERT(!channel_exists(f_ctl, "body0_pdata"));
    TEST_ASSERT(!channel_exists(f_ctl, "body11_pid"));

    test_teardown();
}

/* ─────────────────────────────────────────
   ENTRY POINT called from test_main.c
───────────────────────────────────────── */
void run_writer_tests(void)
{
    test_imu_channel_count();
    test_imu_field_values();
    test_imu_null_safety();

    test_navigation_channel_count();
    test_navigation_field_values();

    test_control_channel_count();
    test_control_field_values();

    test_guidance_channel_count();

    test_gnss_channel_count();
    test_gnss_fixed_field_values();

    test_fault_channel_count();
    test_fault_field_values();

    test_health_channel_count();

    test_gimbal_channel_count();
    test_gimbal_field_values();

    test_ecfault_channel_count();
    test_ecfault_field_values();

    test_motor_channel_count();
    test_motor_field_values();

    test_spi_channel_count();
    test_spi_body_values();

    test_sequencer_channel_count();
    test_sequencer_field_values();

    test_writers_isolated_per_pipe();
}