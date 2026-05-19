#ifndef MOCK_PIPES_H
#define MOCK_PIPES_H

/* * mock_pipes.h 
 * ------------
 * Include the real headers FIRST so that the types match exactly.
 */
#include "../../config/pipe_config.h"  /* The real pipe_config_t */
#include "../../core/job_pool.h"       /* The real packet_job_t */

/* Override TDMS_DIR for testing safety */
#ifdef TDMS_DIR
#undef TDMS_DIR
#endif
#define TDMS_DIR "/tmp/tdms_test"

/* Pipe index constants used in the tests */
#define PIPE_IDX_IMU        0
#define PIPE_IDX_NAVIGATION 1
#define PIPE_IDX_CONTROL    2
#define PIPE_IDX_GUIDANCE   3
#define PIPE_IDX_GNSS       4
#define PIPE_IDX_FAULT      5
#define PIPE_IDX_HEALTH     6
#define PIPE_IDX_GIMBAL     7
#define PIPE_IDX_ECFAULT    8
#define PIPE_IDX_MOTOR      9
#define PIPE_IDX_SPI        10
#define PIPE_IDX_SEQUENCER  11
#define MOCK_PIPE_COUNT     12

extern pipe_config_t g_pipes[];
extern int           g_pipe_count;

/* * Macro to instantiate the table. Note: Ensure field count 
 * matches your actual pipe_config_t struct definition.
 */
#define DEFINE_MOCK_PIPES                                                    \
pipe_config_t g_pipes[] = {                                                  \
    { "test_imu",        9001, 0, NULL, sizeof(imu_ipc_t),        NULL,NULL,NULL,NULL,NULL }, \
    { "test_navigation", 9002, 0, NULL, sizeof(navigation_ipc_t), NULL,NULL,NULL,NULL,NULL }, \
    { "test_control",    9003, 0, NULL, sizeof(control_ipc_t),    NULL,NULL,NULL,NULL,NULL }, \
    { "test_guidance",   9004, 0, NULL, sizeof(guidance_ipc_t),   NULL,NULL,NULL,NULL,NULL }, \
    { "test_gnss",       9005, 0, NULL, sizeof(gnss_ipc_t),       NULL,NULL,NULL,NULL,NULL }, \
    { "test_fault",      9006, 0, NULL, sizeof(fault_ipc_t),      NULL,NULL,NULL,NULL,NULL }, \
    { "test_health",     9007, 0, NULL, sizeof(health_ipc_t),     NULL,NULL,NULL,NULL,NULL }, \
    { "test_gimbal",     9008, 0, NULL, sizeof(gimbal_ipc_t),     NULL,NULL,NULL,NULL,NULL }, \
    { "test_ecfault",    9009, 0, NULL, sizeof(ec_fault_ipc_t),   NULL,NULL,NULL,NULL,NULL }, \
    { "test_motor",      9010, 0, NULL, sizeof(motor_ipc_t),      NULL,NULL,NULL,NULL,NULL }, \
    { "test_spi",        9011, 0, NULL, sizeof(spi_ipc_t),        NULL,NULL,NULL,NULL,NULL }, \
    { "test_sequencer",  9012, 0, NULL, sizeof(sequencer_ipc_t),  NULL,NULL,NULL,NULL,NULL }, \
};                                                                           \
int g_pipe_count = MOCK_PIPE_COUNT;

#endif