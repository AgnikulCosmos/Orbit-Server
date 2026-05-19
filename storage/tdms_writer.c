#include "tdms_writer.h"
#include "tdms_core.h"
#include "../config/packets.h"
#include "../core/job_pool.h"

/* ── SEQUENCER ── */
void tdms_write_sequencer(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    sequencer_ipc_t *p = (sequencer_ipc_t *)job->raw;

    tdms_write_channel(f, "timestamp",          (float)p->timestamp);
    tdms_write_channel(f, "phase_id",           (float)p->phase_id);
    tdms_write_channel(f, "cmd_source",         (float)p->cmd_source);
    tdms_write_channel(f, "sequence_id",        (float)p->sequence_id);
    tdms_write_channel(f, "command_id",         (float)p->command_id);
    tdms_write_channel(f, "execution_computer", (float)p->execution_computer);
    tdms_write_channel(f, "command_category",   (float)p->command_category);
    tdms_write_channel(f, "module",             (float)p->module);
    tdms_write_channel(f, "submodule",          (float)p->submodule);
    tdms_write_channel(f, "valve_function",     (float)p->valve_function);
    tdms_write_channel(f, "command_state",      (float)p->command_state);
    tdms_write_channel(f, "engine_count",       (float)p->engine_count);
    for (int i = 0; i < MAX_ENGINE_IDS; i++) {
        char name[32];
        snprintf(name, sizeof(name), "engine_id_%d", i);
        tdms_write_channel(f, name, (float)p->engine_id[i]);
    }
    tdms_commit(f);
}

/* ── IMU ── */
void tdms_write_imu(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    imu_ipc_t *p = (imu_ipc_t *)job->raw;

    tdms_write_channel(f, "ph",        (float)p->ph);
    tdms_write_channel(f, "timestamp", (float)p->timestamp);
    for (int i = 0; i < 12; i++) {
        char name[32];
        snprintf(name, sizeof(name), "body%d_pid",   i); tdms_write_channel(f, name, (float)p->body[i].pid);
        snprintf(name, sizeof(name), "body%d_pdata", i); tdms_write_channel(f, name, (float)p->body[i].pdata);
    }
    tdms_commit(f);
}

/* ── NAVIGATION ── */
void tdms_write_navigation(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    navigation_ipc_t *p = (navigation_ipc_t *)job->raw;

    tdms_write_channel(f, "ph",        (float)p->ph);
    tdms_write_channel(f, "timestamp", (float)p->timestamp);
    for (int i = 0; i < 13; i++) {
        char name[32];
        snprintf(name, sizeof(name), "body%d_pid",   i); tdms_write_channel(f, name, (float)p->body[i].pid);
        snprintf(name, sizeof(name), "body%d_pdata", i); tdms_write_channel(f, name, (float)p->body[i].pdata);
    }
    tdms_commit(f);
}

/* ── CONTROL ── */
void tdms_write_control(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    control_ipc_t *p = (control_ipc_t *)job->raw;

    tdms_write_channel(f, "ph",         (float)p->ph);
    tdms_write_channel(f, "timestamp",  (float)p->timestamp);
    tdms_write_channel(f, "pitch_data", (float)p->pitch_data);
    tdms_write_channel(f, "yaw_data",   (float)p->yaw_data);
    tdms_write_channel(f, "rcs_cmd",    (float)p->rcs_cmd);
    tdms_commit(f);
}

/* ── GUIDANCE ── */
void tdms_write_guidance(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    guidance_ipc_t *p = (guidance_ipc_t *)job->raw;

    tdms_write_channel(f, "ph",        (float)p->ph);
    tdms_write_channel(f, "timestamp", (float)p->timestamp);
    for (int i = 0; i < 7; i++) {
        char name[32];
        snprintf(name, sizeof(name), "body%d_pid",   i); tdms_write_channel(f, name, (float)p->body[i].pid);
        snprintf(name, sizeof(name), "body%d_pdata", i); tdms_write_channel(f, name, (float)p->body[i].pdata);
    }
    tdms_commit(f);
}

/* ── GNSS ── */
void tdms_write_gnss(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    gnss_ipc_t *p = (gnss_ipc_t *)job->raw;

    tdms_write_channel(f, "ph",             (float)p->ph);
    tdms_write_channel(f, "timestamp",      (float)p->timestamp);
    tdms_write_channel(f, "GGA_indicator",  (float)p->GGA_indicator);
    tdms_write_channel(f, "GGA_altitude",   (float)p->GGA_altitude);
    tdms_write_channel(f, "GGA_separation", (float)p->GGA_separation);
    for (int i = 0; i < 3;  i++) { char n[32]; snprintf(n,sizeof(n),"body8_%d_pdata",   i); tdms_write_channel(f,n,(float)p->body8[i].pdata);   }
    for (int i = 0; i < 2;  i++) { char n[32]; snprintf(n,sizeof(n),"body32_%d_pdata",  i); tdms_write_channel(f,n,(float)p->body32[i].pdata);  }
    for (int i = 0; i < 4;  i++) { char n[32]; snprintf(n,sizeof(n),"body32_1_%d_pdata",i); tdms_write_channel(f,n,(float)p->body32_1[i].pdata);}
    for (int i = 0; i < 2;  i++) { char n[32]; snprintf(n,sizeof(n),"body8_1_%d_pdata", i); tdms_write_channel(f,n,(float)p->body8_1[i].pdata); }
    for (int i = 0; i < 25; i++) { char n[32]; snprintf(n,sizeof(n),"body32_2_%d_pdata",i); tdms_write_channel(f,n,(float)p->body32_2[i].pdata);}
    tdms_commit(f);
}

/* ── FAULT ── */
void tdms_write_fault(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    fault_ipc_t *p = (fault_ipc_t *)job->raw;

    tdms_write_channel(f, "ph",           (float)p->ph);
    tdms_write_channel(f, "timestamp",    (float)p->timestamp);
    tdms_write_channel(f, "fault_status", (float)p->fault_status);
    tdms_write_channel(f, "status",       (float)p->status);
    tdms_write_channel(f, "data",         (float)p->data);
    tdms_commit(f);
}

/* ── HEALTH ── */
void tdms_write_health(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    health_ipc_t *p = (health_ipc_t *)job->raw;

    tdms_write_channel(f, "ph",        (float)p->ph);
    tdms_write_channel(f, "timestamp", (float)p->timestamp);
    for (int i = 0; i < 3; i++) {
        char name[32];
        snprintf(name, sizeof(name), "body%d_pdata", i);
        tdms_write_channel(f, name, (float)p->body[i].pdata);
    }
    tdms_commit(f);
}

/* ── GIMBAL ── */
void tdms_write_gimbal(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    gimbal_ipc_t *p = (gimbal_ipc_t *)job->raw;

    tdms_write_channel(f, "timestamp",                      (float)p->timestamp);
    tdms_write_channel(f, "pitch_gimbal_stroke_length",     (float)p->pitch_gimbal_stroke_length);
    tdms_write_channel(f, "yaw_gimbal_stroke_length",       (float)p->yaw_gimbal_stroke_length);
    tdms_write_channel(f, "pitch_gimbal_stroke_feedback",   (float)p->pitch_gimbal_stroke_length_feedback);
    tdms_write_channel(f, "yaw_gimbal_stroke_feedback",     (float)p->yaw_gimbal_stroke_length_feedback);
    tdms_write_channel(f, "pitch_gimbal_voltage",           (float)p->pitch_gimbal_voltage);
    tdms_write_channel(f, "pitch_gimbal_current",           (float)p->pitch_gimbal_current);
    tdms_write_channel(f, "pitch_gimbal_temperature",       (float)p->pitch_gimbal_temperature);
    tdms_write_channel(f, "yaw_gimbal_voltage",             (float)p->yaw_gimbal_voltage);
    tdms_write_channel(f, "yaw_gimbal_current",             (float)p->yaw_gimbal_current);
    tdms_write_channel(f, "yaw_gimbal_temperature",         (float)p->yaw_gimbal_temperature);
    tdms_write_channel(f, "gimbal_health_status_and_error", (float)p->gimbal_health_status_and_error);
    tdms_commit(f);
}

/* ── EC FAULT ── */
void tdms_write_ecfault(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    ec_fault_ipc_t *p = (ec_fault_ipc_t *)job->raw;

    tdms_write_channel(f, "timestamp",                 (float)p->timestamp);
    tdms_write_channel(f, "fault_id",                  (float)p->fault_id);
    tdms_write_channel(f, "engine_computer_status_ID", (float)p->engine_computer_status_ID);
    tdms_commit(f);
}

/* ── MOTOR ── */
void tdms_write_motor(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    motor_ipc_t *p = (motor_ipc_t *)job->raw;

    tdms_write_channel(f, "timestamp",      (float)p->timestamp);
    tdms_write_channel(f, "motor_run_ack",  (float)p->motor_run_ack);
    tdms_write_channel(f, "run_duty_ratio", (float)p->run_duty_ratio);
    tdms_write_channel(f, "gspeed_gui",     (float)p->gspeed_gui);
    tdms_write_channel(f, "gspeed_uc",      (float)p->gspeed_uc);
    tdms_write_channel(f, "vspeed_gui",     (float)p->vspeed_gui);
    tdms_write_channel(f, "vspeed_uc",      (float)p->vspeed_uc);
    tdms_write_channel(f, "Idc_gui",        (float)p->Idc_gui);
    tdms_write_channel(f, "Idc_uc",         (float)p->Idc_uc);
    tdms_write_channel(f, "Vdc_gui",        (float)p->Vdc_gui);
    tdms_write_channel(f, "Vdc_uc",         (float)p->Vdc_uc);
    tdms_write_channel(f, "m_state",        (float)p->m_state);
    tdms_commit(f);
}

/* ── SPI ── */
void tdms_write_spi(packet_job_t *job)
{
    tdms_file_t *f = tdms_find_file(job->cfg);
    if (!f) return;
    spi_ipc_t *p = (spi_ipc_t *)job->raw;

    tdms_write_channel(f, "timestamp", (float)p->timestamp);
    for (int i = 0; i < 8; i++) {
        char name[32];
        snprintf(name, sizeof(name), "body%d_pid",  i); tdms_write_channel(f, name, (float)p->body[i].pid);
        snprintf(name, sizeof(name), "body%d_data", i); tdms_write_channel(f, name, (float)p->body[i].data);
    }
    tdms_commit(f);
}