#include <string.h>
#include "parsers.h"



/* ── Generic Wrapper (The "Contract" implementation) ── */
int parse_sequencer(const void *raw, void *out, size_t len) {
    /* Explicitly cast here so do_parse_sequencer remains type-safe */
    if (!raw || !out) return PARSE_ERR_NULL;
    if (len < sizeof(sequencer_ipc_t)) return PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(sequencer_ipc_t));
    return (int)PARSE_OK;
}

/* wrapper for IMU */
int parse_imu(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(imu_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(imu_ipc_t));
    return (int)PARSE_OK;
}
int parse_nav(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(navigation_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(navigation_ipc_t));
    return (int)PARSE_OK;
}
int parse_control(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(control_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(control_ipc_t));
    return (int)PARSE_OK;
}
int parse_guidance(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(guidance_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(guidance_ipc_t));
    return (int)PARSE_OK;
}
int parse_gnss(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(gnss_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(gnss_ipc_t));
    return (int)PARSE_OK;
}
int parse_fault(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(fault_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(fault_ipc_t));
    return (int)PARSE_OK;
}
int parse_health(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(health_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(health_ipc_t));
    return (int)PARSE_OK;
}
int parse_gimbal(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(gimbal_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(gimbal_ipc_t));
    return (int)PARSE_OK;
}
int parse_ecfault(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(ec_fault_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(ec_fault_ipc_t));
    return (int)PARSE_OK;
}
int parse_motor(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(motor_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(motor_ipc_t));
    return (int)PARSE_OK;
}
int parse_spi(const void *raw, void *out, size_t len) {
    if (!raw || !out) return (int)PARSE_ERR_NULL;
    if (len < sizeof(motor_ipc_t)) return (int)PARSE_ERR_SIZE;
    memcpy(out, raw, sizeof(motor_ipc_t));
    return (int)PARSE_OK;
}
