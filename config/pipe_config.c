#include "pipe_config.h"
#include "../pipeline/parsers.h"
#include "../pipeline/converters.h"
#include "../network/forwarder.h"
#include "../storage/store.h"
#include "../config/packets.h"
#include "../storage/binlog.h"
#include "../storage/csv_log.h"
#include "../storage/tdms_writer.h"
#include "../network/zmq_forwarder.h"


/* ─────────────────────────────────────────
   CONFIG TABLE
   One row = one TCP port = one pipeline
   Add rows here to scale to 200+ ports
   Everything else scales automatically
───────────────────────────────────────── */
#define upperstage = '';
#define lowerstage = '';
#define middlestage = '';
pipe_config_t g_pipes[] = {
    // upper stage flight computer
    {
        .name        = "upper_stage_imu",
        .src_port    = 10012,
        .dst_port    = 12000,
        .dst_ip      = "127.0.0.1",
        .packet_size = sizeof(imu_ipc_t),
        .parser      = parse_imu,
        .converter   = convert_imu,
        .store       = store_imu,
        .forward     = zmq_forward_imu,
        .writer      = tdms_write_imu
    },
    {
        .name        = "upper_stage_navigation",
        .src_port    = 10013,
        .dst_port    = 12001,
        .dst_ip      = "127.0.0.1",
        .packet_size = sizeof(navigation_ipc_t),
        .parser      = parse_nav,
        .converter   = convert_nav,
        .store       = store_nav,
        .forward     = zmq_forward_navigation,
        .writer      = tdms_write_navigation
    },
    {
        .name        = "upper_stage_control",
        .src_port    = 10014,
        .dst_port    = 12002,
        .dst_ip      = "127.0.0.1",
        .packet_size = sizeof(control_ipc_t),
        .parser      = parse_control,
        .converter   = convert_control,
        .store       = store_control,
        .forward     = zmq_forward_control,
        .writer      = tdms_write_control
    },
    // {
    //     .name        = "upper_stage_guidance",
    //     .src_port    = 10015,
    //     .dst_port    = 12003,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(guidance_ipc_t),
    //     .parser      = parse_guidance,
    //     .converter   = convert_guidance,
    //     .store       = store_guidance,
    //     .forward     = zmq_forward_guidance,
    //     .writer      = tdms_write_guidance
    // },
    // {   .name        = "fchealth",
    //     .src_port    = 10016,
    //     .dst_port    = 12004,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(health_ipc_t),
    //     .parser      = parse_health,
    //     .converter   = convert_health,
    //     .store       = store_health,
    //     .forward     = zmq_forward_health,
    //     .writer      = tdms_write_health
    // },
    // {
    //     .name        = "upper_stage_gnss",
    //     .src_port    = 10017,
    //     .dst_port    = 12005,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(gnss_ipc_t),
    //     .parser      = parse_gnss,
    //     .converter   = convert_gnss,
    //     .store       = store_gnss,
    //     .forward     = zmq_forward_gnss,
    //     .writer      = tdms_write_gnss
    // },
    // {
    //     .name        = "upper_stage_fcfault",
    //     .src_port    = 10018,
    //     .dst_port    = 12006,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(fault_ipc_t),
    //     .parser      = parse_fault,
    //     .converter   = convert_fault,
    //     .store       = store_fault,
    //     .forward     = zmq_forward_fault,
    //     .writer      = tdms_write_fault
    // },
    // {
    //     .name        = "upper_stage_sequencer",
    //     .src_port    = 10019,
    //     .dst_port    = 12007,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(sequencer_ipc_t),
    //     .parser      = parse_sequencer,
    //     .converter   = convert_sequencer,
    //     .store       = store_sequencer,
    //     .forward     = zmq_forward_sequencer,
    //     .writer      = tdms_write_sequencer
    // },

    // // Lower stage Flight Computer
    // {
    //     .name        = "lower_stage_imu",
    //     .src_port    = 50012,
    //     .dst_port    = 12008,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(imu_ipc_t),
    //     .parser      = parse_imu,
    //     .converter   = convert_imu,
    //     .store       = store_imu,
    //     .forward     = zmq_forward_imu,
    //     .writer      = tdms_write_imu
    // },
    // {
    //     .name        = "lower_stage_navigation",
    //     .src_port    = 50013,
    //     .dst_port    = 12009,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(navigation_ipc_t),
    //     .parser      = parse_nav,
    //     .converter   = convert_nav,
    //     .store       = store_nav,
    //     .forward     = zmq_forward_navigation,
    //     .writer      = tdms_write_navigation
    // },
    // {
    //     .name        = "lower_stage_control",
    //     .src_port    = 50014,
    //     .dst_port    = 12010,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(control_ipc_t),
    //     .parser      = parse_control,
    //     .converter   = convert_control,
    //     .store       = store_control,
    //     .forward     = zmq_forward_control,
    //     .writer      = tdms_write_control
    // },
    // {
    //     .name        = "lower_stage_guidance",
    //     .src_port    = 50015,
    //     .dst_port    = 12011,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(guidance_ipc_t),
    //     .parser      = parse_guidance,
    //     .converter   = convert_guidance,
    //     .store       = store_guidance,
    //     .forward     = zmq_forward_guidance,
    //     .writer      = tdms_write_guidance
    // },
    // {   .name        = "lower_stage_fchealth",
    //     .src_port    = 50016,
    //     .dst_port    = 12012,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(health_ipc_t),
    //     .parser      = parse_health,
    //     .converter   = convert_health,
    //     .store       = store_health,
    //     .forward     = zmq_forward_health,
    //     .writer      = tdms_write_health
    // },
    // {
    //     .name        = "lower_stage_gnss",
    //     .src_port    = 50017,
    //     .dst_port    = 12013,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(gnss_ipc_t),
    //     .parser      = parse_gnss,
    //     .converter   = convert_gnss,
    //     .store       = store_gnss,
    //     .forward     = zmq_forward_gnss,
    //     .writer      = tdms_write_gnss
    // },
    {
        .name        = "lower_stage_fcfault",
        .src_port    = 50018,
        .dst_port    = 12014,
        .dst_ip      = "127.0.0.1",
        .packet_size = sizeof(fault_ipc_t),
        .parser      = parse_fault,
        .converter   = convert_fault,
        .store       = store_fault,
        .forward     = forward_fault,
        .writer      = csv_writer
    },
    {
        .name        = "lower_stage_sequencer",
        .src_port    = 50019,
        .dst_port    = 12015,
        .dst_ip      = "127.0.0.1",
        .packet_size = sizeof(sequencer_ipc_t),
        .parser      = parse_sequencer,
        .converter   = convert_sequencer,
        .store       = store_sequencer,
        .forward     = forward_sequencer,
        .writer      = csv_writer
    },
    // {
    //     .name        = "lower_stage_gridfin",
    //     .src_port    = 50020,
    //     .dst_port    = 50020,
    //     .dst_ip      = "1.1.1.96",
    //     .packet_size = sizeof(gridfin_ipc_t),
    //     .parser      = parse_gridfin,
    //     .converter   = convert_gridfin,
    //     .store       = store_gridfin,
    //     .forward     = forward_gridfin,
    //     .writer      = csv_writer
    // },

// Upper Stage Engine Computer


    // {   .name        = "Upper_Stage_gimbal0",
    //     .src_port    = 10000,
    //     .dst_port    = 12015,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(gimbal_ipc_t),
    //     .parser      = parse_gimbal,
    //     .converter   = convert_gimbal,
    //     .store       = store_gimbal,
    //     .forward     = forward_gimbal,
    //     .writer      = csv_writer
    // },

    // //Add upper stage seq here


    // {   .name        = "ecfault",
    //     .src_port    = 10002,
    //     .dst_port    = 12016,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(ec_fault_ipc_t),
    //     .parser      = parse_ecfault,
    //     .converter   = convert_ecfault,
    //     .store       = store_ecfault,
    //     .forward     = forward_ecfault,
    //     .writer      = csv_writer
    // },
    // {   .name        = "upper_stage_motor_lox",
    //     .src_port    = 10003,
    //     .dst_port    = 12017,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "upper_stage_motor_atf",
    //     .src_port    = 10004,
    //     .dst_port    = 12018,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "upper_stage_spi_1",
    //     .src_port    = 10005,
    //     .dst_port    = 12019,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(spi_ipc_t),
    //     .parser      = parse_spi,
    //     .converter   = convert_spi,
    //     .store       = store_spi,
    //     .forward     = forward_spi,
    //     .writer      = csv_writer
    // },
    // {   .name        = "upper_stage_spi_2",
    //     .src_port    = 10006,
    //     .dst_port    = 12020,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(spi_ipc_t),
    //     .parser      = parse_spi,
    //     .converter   = convert_spi,
    //     .store       = store_spi,
    //     .forward     = forward_spi,
    //     .writer      = csv_writer
    // },

    // //Middle stage Engine Computer

    
    // {   .name        = "Middle_stage_ecfault",
    //     .src_port    = 60004,
    //     .dst_port    = 12021,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(ec_fault_ipc_t),
    //     .parser      = parse_ecfault,
    //     .converter   = convert_ecfault,
    //     .store       = store_ecfault,
    //     .forward     = forward_ecfault,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middle_stage_motor0_lox",
    //     .src_port    = 60005,
    //     .dst_port    = 12022,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middle_stage_motor0_atf",
    //     .src_port    = 60006,
    //     .dst_port    = 12023,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middle_stage_motor1_lox",
    //     .src_port    = 60007,
    //     .dst_port    = 12024,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middle_stage_motor1_atf",
    //     .src_port    = 60008,
    //     .dst_port    = 12025,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middle_stage_motor2_lox",
    //     .src_port    = 60009,
    //     .dst_port    = 12026,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middle_stage_motor2_atf",
    //     .src_port    = 60010,
    //     .dst_port    = 12027,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middle_stage_spi_1",
    //     .src_port    = 60011,
    //     .dst_port    = 12028,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(spi_ipc_t),
    //     .parser      = parse_spi,
    //     .converter   = convert_spi,
    //     .store       = store_spi,
    //     .forward     = forward_spi,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Middel_stage_spi_2",
    //     .src_port    = 60012,
    //     .dst_port    = 12029,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(spi_ipc_t),
    //     .parser      = parse_spi,
    //     .converter   = convert_spi,
    //     .store       = store_spi,
    //     .forward     = forward_spi,
    //     .writer      = csv_writer
    // },
    //  {  .name        = "Middle_stage_spi_3",
    //     .src_port    = 60013,
    //     .dst_port    = 12030,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(spi_ipc_t),
    //     .parser      = parse_spi,
    //     .converter   = convert_spi,
    //     .store       = store_spi,
    //     .forward     = forward_spi,
    //     .writer      = csv_writer
    // },

    // //Lower STage Engine COmputer
    
    // {   .name        = "Lower_Stage_gimbal0",
    //     .src_port    = 45000,
    //     .dst_port    = 12031,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(gimbal_ipc_t),
    //     .parser      = parse_gimbal,
    //     .converter   = convert_gimbal,
    //     .store       = store_gimbal,
    //     .forward     = forward_gimbal,
    //     .writer      = csv_writer
    // },
     
    // {   .name        = "Lower_Stage_gimbal1",
    //     .src_port    = 45001,
    //     .dst_port    = 12032,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(gimbal_ipc_t),
    //     .parser      = parse_gimbal,
    //     .converter   = convert_gimbal,
    //     .store       = store_gimbal,
    //     .forward     = forward_gimbal,
    //     .writer      = csv_writer
    // },
     
    // {   .name        = "Lower_Stage_gimbal2",
    //     .src_port    = 45002,
    //     .dst_port    = 12033,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(gimbal_ipc_t),
    //     .parser      = parse_gimbal,
    //     .converter   = convert_gimbal,
    //     .store       = store_gimbal,
    //     .forward     = forward_gimbal,
    //     .writer      = csv_writer
    // },



    // //Add upper stage seq here


    // {   .name        = "Lower_stage_ecfault",
    //     .src_port    = 45004,
    //     .dst_port    = 12034,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(ec_fault_ipc_t),
    //     .parser      = parse_ecfault,
    //     .converter   = convert_ecfault,
    //     .store       = store_ecfault,
    //     .forward     = forward_ecfault,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_motor0_lox",
    //     .src_port    = 45005,
    //     .dst_port    = 12035,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_motor0_atf",
    //     .src_port    = 45006,
    //     .dst_port    = 12036,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_motor1_lox",
    //     .src_port    = 45007,
    //     .dst_port    = 12037,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_motor1_atf",
    //     .src_port    = 45008,
    //     .dst_port    = 12038,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_motor2_lox",
    //     .src_port    = 45009,
    //     .dst_port    = 12039,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_motor2_atf",
    //     .src_port    = 45010,
    //     .dst_port    = 12040,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(motor_ipc_t),
    //     .parser      = parse_motor,
    //     .converter   = convert_motor,
    //     .store       = store_motor,
    //     .forward     = forward_motor,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_spi_1",
    //     .src_port    = 45011,
    //     .dst_port    = 12041,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(spi_ipc_t),
    //     .parser      = parse_spi,
    //     .converter   = convert_spi,
    //     .store       = store_spi,
    //     .forward     = forward_spi,
    //     .writer      = csv_writer
    // },
    // {   .name        = "Lower_stage_spi_2",
    //     .src_port    = 45012,
    //     .dst_port    = 12042,
    //     .dst_ip      = "127.0.0.1",
    //     .packet_size = sizeof(spi_ipc_t),
    //     .parser      = parse_spi,
    //     .converter   = convert_spi,
    //     .store       = store_spi,
    //     .forward     = forward_spi,
    //     .writer      = csv_writer
    // },
     {   .name        = "Lower_stage_spi_3",
        .src_port    = 45013,
        .dst_port    = 12041,
        .dst_ip      = "127.0.0.1",
        .packet_size = sizeof(spi_ipc_t),
        .parser      = parse_spi,
        .converter   = convert_spi,
        .store       = store_spi,
        .forward     = forward_spi,
        .writer      = csv_writer
    }

    

    /* scale: add entries here */
};

int g_pipe_count = sizeof(g_pipes) / sizeof(g_pipes[0]);