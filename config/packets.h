#ifndef PACKETS_H
#define PACKETS_H

#include <stdint.h>

#define MAX_ENGINE_IDS 10

typedef struct __attribute__((__packed__)) {
    uint32_t timestamp;
    uint8_t  phase_id;
    uint8_t  cmd_source;
    uint8_t  sequence_id;
    uint16_t command_id;
    uint8_t  checksum;
    uint8_t  execution_computer;
    uint8_t  command_category;
    uint8_t  module;
    uint8_t  submodule;
    uint8_t  valve_function;
    uint8_t  command_state;
    uint8_t  engine_id[MAX_ENGINE_IDS];
    uint8_t  engine_count;
} sequencer_ipc_t;

typedef struct __attribute__((packed))
{
    uint8_t ph;
    uint32_t timestamp;
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint32_t pdata;
    } body[12];
} imu_ipc_t; // imu 

typedef struct __attribute__((packed))
{
    uint8_t ph;
    uint32_t timestamp;
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint32_t pdata;
    } body[13];
} navigation_ipc_t; 

typedef struct __attribute__((packed))
{
    uint8_t ph;
    uint32_t timestamp;
    uint8_t pid1;
    uint16_t pitch_data;
    uint8_t pid2;
    uint16_t yaw_data;
    uint8_t pid3;
    uint16_t rcs_cmd;
} control_ipc_t;

typedef struct __attribute__((packed))
{
    uint8_t ph;
    uint32_t timestamp;
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint32_t pdata;
    } body[7];
} guidance_ipc_t; // guid chennal

typedef struct __attribute__((packed))
{
    uint8_t ph;
    uint32_t timestamp;
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint8_t pdata;
    } body8[3];
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint32_t pdata;
    } body32[2];
    uint8_t pid1;
    uint16_t GGA_indicator;
    uint8_t pid2;
    uint32_t GGA_altitude;
    uint8_t pid3;
    uint16_t GGA_separation;
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint32_t pdata;
    } body32_1[4];
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint8_t pdata;
    } body8_1[2];
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint32_t pdata;
    } body32_2[25];
} gnss_ipc_t; 

typedef struct __attribute__((packed))
{
    uint8_t ph;
    uint32_t timestamp;
    uint8_t pid1;
    uint8_t fault_status;
    uint8_t pid2;
    uint32_t status;
    uint8_t pid3;
    int64_t data; 
} fault_ipc_t;

typedef struct __attribute__((packed))
{
    uint8_t ph;
    uint32_t timestamp;
    struct __attribute__((packed))
    {
        uint8_t pid;
        uint8_t pdata;
    } body[3];
} health_ipc_t;

typedef struct __attribute__((packed))
{
    uint8_t size;
    uint8_t src_id : 4;
    uint8_t des_id : 4;
    uint8_t parameter_count;
    uint32_t timestamp;

    uint8_t pid1;
    uint16_t pitch_gimbal_stroke_length;
    uint8_t pid2;
    uint16_t yaw_gimbal_stroke_length;
    uint8_t pid3;
    uint16_t pitch_gimbal_stroke_length_feedback;
    uint8_t pid4;
    uint16_t yaw_gimbal_stroke_length_feedback;
    uint8_t pid5;
    uint8_t pitch_gimbal_voltage;
    uint8_t pid6;
    uint8_t pitch_gimbal_current;
    uint8_t pid7;
    uint8_t pitch_gimbal_temperature;
    uint8_t pid8;
    uint8_t yaw_gimbal_voltage;
    uint8_t pid9;
    uint8_t yaw_gimbal_current;
    uint8_t pid10;
    uint8_t yaw_gimbal_temperature;
    uint8_t pid11;
    uint32_t gimbal_health_status_and_error;
} gimbal_ipc_t;

typedef struct __attribute__((packed))
{
    uint8_t size;
    uint8_t src_id: 4;
    uint8_t des_id: 4;
    uint8_t parameter_count;
    uint32_t timestamp;

    uint8_t pid1;
    uint8_t fault_id;
    uint8_t pid2;
    uint32_t engine_computer_status_ID;

} ec_fault_ipc_t; // ec fault

typedef struct __attribute__((packed))
{
    uint8_t size;
    uint8_t src_id : 4;
    uint8_t des_id : 4;
    uint8_t parameter_count;
    uint32_t timestamp;

    uint8_t pid0;
    uint8_t start_of_frame;

    uint8_t pid1;
    uint8_t Packet_id;

    uint8_t pid2;
    uint8_t motor_run_ack;

    uint8_t pid3;
    uint8_t run_duty_ratio;

    uint8_t pid4;
    uint8_t gspeed_gui;

    uint8_t pid5;
    uint8_t gspeed_uc;

    uint8_t pid6;
    uint8_t vspeed_gui;

    uint8_t pid7;
    uint8_t vspeed_uc;

    uint8_t pid8;
    uint8_t Idc_gui;

    uint8_t pid9;
    uint8_t Idc_uc;

    uint8_t pid10;
    uint8_t Vdc_gui;

    uint8_t pid11;
    uint8_t Vdc_uc;

    uint8_t pid12;
    uint8_t zero1;

    uint8_t pid13;
    uint8_t zero2;

    uint8_t pid14;
    uint8_t m_state;

    uint8_t pid15;
    uint8_t checksum;

} motor_ipc_t;

typedef struct __attribute__((packed))
{
    uint16_t size;
    uint16_t src_id : 4; // Source ID
    uint16_t des_id : 4; // des ID
                        // uint8_t parameter_count;
    uint64_t timestamp;
    struct __attribute__((packed))
    {
        uint16_t pid;
        uint32_t data;
    } body[8];
} spi_ipc_t;
#endif 
/* PACKETS_H */