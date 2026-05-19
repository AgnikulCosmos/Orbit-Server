#ifndef MOCK_PACKETS_H
#define MOCK_PACKETS_H

/*
 * mock_packets.h
 * --------------
 * Factory functions for every IPC packet type.
 * Every field is filled with a fixed, known value so tests can
 * assert exact channel values after writing.
 *
 * Convention:
 *   - timestamp  = 1000  (small enough to survive float cast, intentional)
 *   - ph         = 0xAB
 *   - body[i].pid   = (uint8_t)(i + 1)
 *   - body[i].pdata = (uint32_t)(i * 10)   for uint32 bodies
 *   - body[i].pdata = (uint8_t) (i + 5)    for uint8  bodies
 */

#include <string.h>
#include "../../config/packets.h"
#include "mock_pipes.h"

/* ──────────────────────────────────────────
   Helper: build a packet_job_t on the stack
────────────────────────────────────────── */

static inline packet_job_t make_job(int pipe_idx, void *raw, size_t len)
{
    packet_job_t job;
    memset(&job, 0, sizeof(job));
    job.cfg = &g_pipes[pipe_idx];

    /* * ERROR FIX: job.raw is an array, use memcpy.
     * We check 'len' against a reasonable max or let it overwrite 
     * based on your struct size.
     */
    if (raw && len > 0) {
        memcpy(job.raw, raw, len);
    }
    
    /* job.raw_len removed as it doesn't exist in your production struct */
    return job;
}

/* ──────────────────────────────────────────
   IMU  (ph + timestamp + 12 bodies)
   Expected channels: 2 + 24 = 26
────────────────────────────────────────── */
static inline imu_ipc_t make_mock_imu(void)
{
    imu_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.ph        = 0xAB;
    p.timestamp = 1000;
    for (int i = 0; i < 12; i++) {
        p.body[i].pid   = (uint8_t)(i + 1);
        p.body[i].pdata = (uint32_t)(i * 10);
    }
    return p;
}

/* ──────────────────────────────────────────
   NAVIGATION  (ph + timestamp + 13 bodies)
   Expected channels: 2 + 26 = 28
────────────────────────────────────────── */
static inline navigation_ipc_t make_mock_navigation(void)
{
    navigation_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.ph        = 0xAB;
    p.timestamp = 1000;
    for (int i = 0; i < 13; i++) {
        p.body[i].pid   = (uint8_t)(i + 1);
        p.body[i].pdata = (uint32_t)(i * 10);
    }
    return p;
}

/* ──────────────────────────────────────────
   CONTROL  (ph + timestamp + pitch + yaw + rcs)
   Expected channels: 5
────────────────────────────────────────── */
static inline control_ipc_t make_mock_control(void)
{
    control_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.ph         = 0xAB;
    p.timestamp  = 1000;
    p.pitch_data = 100;
    p.yaw_data   = 200;
    p.rcs_cmd    = 300;
    return p;
}

/* ──────────────────────────────────────────
   GUIDANCE  (ph + timestamp + 7 bodies)
   Expected channels: 2 + 14 = 16
────────────────────────────────────────── */
static inline guidance_ipc_t make_mock_guidance(void)
{
    guidance_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.ph        = 0xAB;
    p.timestamp = 1000;
    for (int i = 0; i < 7; i++) {
        p.body[i].pid   = (uint8_t)(i + 1);
        p.body[i].pdata = (uint32_t)(i * 10);
    }
    return p;
}

/* ──────────────────────────────────────────
   GNSS  — complex layout
   Expected channels: 5 fixed + 3+2+4+2+25 = 41
────────────────────────────────────────── */
static inline gnss_ipc_t make_mock_gnss(void)
{
    gnss_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.ph             = 0xAB;
    p.timestamp      = 1000;
    p.GGA_indicator  = 10;
    p.GGA_altitude   = 500;
    p.GGA_separation = 20;
    for (int i = 0; i < 3;  i++) { p.body8[i].pid    = i+1; p.body8[i].pdata    = (uint8_t)(i+5);  }
    for (int i = 0; i < 2;  i++) { p.body32[i].pid   = i+1; p.body32[i].pdata   = (uint32_t)(i*10);}
    for (int i = 0; i < 4;  i++) { p.body32_1[i].pid = i+1; p.body32_1[i].pdata = (uint32_t)(i*10);}
    for (int i = 0; i < 2;  i++) { p.body8_1[i].pid  = i+1; p.body8_1[i].pdata  = (uint8_t)(i+5);  }
    for (int i = 0; i < 25; i++) { p.body32_2[i].pid = i+1; p.body32_2[i].pdata = (uint32_t)(i*10);}
    return p;
}

/* ──────────────────────────────────────────
   FAULT  (ph + timestamp + fault_status + status + data)
   Expected channels: 5
────────────────────────────────────────── */
static inline fault_ipc_t make_mock_fault(void)
{
    fault_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.ph           = 0xAB;
    p.timestamp    = 1000;
    p.fault_status = 1;
    p.status       = 99;
    p.data         = -42;
    return p;
}

/* ──────────────────────────────────────────
   HEALTH  (ph + timestamp + 3 bodies)
   Expected channels: 2 + 3 = 5
────────────────────────────────────────── */
static inline health_ipc_t make_mock_health(void)
{
    health_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.ph        = 0xAB;
    p.timestamp = 1000;
    for (int i = 0; i < 3; i++) {
        p.body[i].pid   = (uint8_t)(i + 1);
        p.body[i].pdata = (uint8_t)(i + 5);
    }
    return p;
}

/* ──────────────────────────────────────────
   GIMBAL  (timestamp + 11 fields)
   Expected channels: 12
────────────────────────────────────────── */
static inline gimbal_ipc_t make_mock_gimbal(void)
{
    gimbal_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.timestamp                          = 1000;
    p.pitch_gimbal_stroke_length         = 10;
    p.yaw_gimbal_stroke_length           = 20;
    p.pitch_gimbal_stroke_length_feedback= 11;
    p.yaw_gimbal_stroke_length_feedback  = 21;
    p.pitch_gimbal_voltage               = 5;
    p.pitch_gimbal_current               = 2;
    p.pitch_gimbal_temperature           = 30;
    p.yaw_gimbal_voltage                 = 5;
    p.yaw_gimbal_current                 = 2;
    p.yaw_gimbal_temperature             = 31;
    p.gimbal_health_status_and_error     = 0;
    return p;
}

/* ──────────────────────────────────────────
   EC FAULT  (timestamp + fault_id + status_ID)
   Expected channels: 3
────────────────────────────────────────── */
static inline ec_fault_ipc_t make_mock_ecfault(void)
{
    ec_fault_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.timestamp               = 1000;
    p.fault_id                = 7;
    p.engine_computer_status_ID = 42;
    return p;
}

/* ──────────────────────────────────────────
   MOTOR  (timestamp + 12 fields)
   Expected channels: 12
────────────────────────────────────────── */
static inline motor_ipc_t make_mock_motor(void)
{
    motor_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.timestamp      = 1000;
    p.motor_run_ack  = 1;
    p.run_duty_ratio = 50;
    p.gspeed_gui     = 100;
    p.gspeed_uc      = 101;
    p.vspeed_gui     = 200;
    p.vspeed_uc      = 201;
    p.Idc_gui        = 10;
    p.Idc_uc         = 11;
    p.Vdc_gui        = 24;
    p.Vdc_uc         = 25;
    p.m_state        = 3;
    return p;
}

/* ──────────────────────────────────────────
   SPI  (timestamp + 8 bodies)
   Expected channels: 1 + 16 = 17
────────────────────────────────────────── */
static inline spi_ipc_t make_mock_spi(void)
{
    spi_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.timestamp = 1000;
    for (int i = 0; i < 8; i++) {
        p.body[i].pid  = (uint16_t)(i + 1);
        p.body[i].data = (uint32_t)(i * 5);
    }
    return p;
}

/* ──────────────────────────────────────────
   SEQUENCER  (12 fixed + MAX_ENGINE_IDS engines)
   Expected channels: 12 + MAX_ENGINE_IDS
────────────────────────────────────────── */
static inline sequencer_ipc_t make_mock_sequencer(void)
{
    sequencer_ipc_t p;
    memset(&p, 0, sizeof(p));
    p.timestamp           = 1000;
    p.phase_id            = 1;
    p.cmd_source          = 2;
    p.sequence_id         = 3;
    p.command_id          = 4;
    p.execution_computer  = 5;
    p.command_category    = 6;
    p.module              = 7;
    p.submodule           = 8;
    p.valve_function      = 9;
    p.command_state       = 10;
    p.engine_count        = MAX_ENGINE_IDS;
    for (int i = 0; i < MAX_ENGINE_IDS; i++)
        p.engine_id[i] = (uint8_t)(i + 1);
    return p;
}

#endif /* MOCK_PACKETS_H */