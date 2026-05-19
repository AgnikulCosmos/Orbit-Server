#include "converters.h"

/* ── Generic Wrapper for Sequencer ── */
int convert_sequencer(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const sequencer_ipc_t *s_in = (const sequencer_ipc_t *)in;
    sequencer_ipc_t *s_out = (sequencer_ipc_t *)out;
    *s_out = *s_in;
    return (int)CONVERT_OK;
}

/* ── Generic Wrapper for IMU ── */
int convert_imu(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const imu_ipc_t *i_in = (const imu_ipc_t *)in;
    imu_ipc_t *i_out = (imu_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}

int convert_nav(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const navigation_ipc_t *i_in = (const navigation_ipc_t *)in;
    navigation_ipc_t *i_out = (navigation_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}

int convert_control(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const control_ipc_t *i_in = (const control_ipc_t *)in;
    control_ipc_t *i_out = (control_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_guidance(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const guidance_ipc_t *i_in = (const guidance_ipc_t *)in;
    guidance_ipc_t *i_out = (guidance_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_gnss(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const gnss_ipc_t *i_in = (const gnss_ipc_t *)in;
    gnss_ipc_t *i_out = (gnss_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_fault(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const fault_ipc_t *i_in = (const fault_ipc_t *)in;
    fault_ipc_t *i_out = (fault_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_health(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const health_ipc_t *i_in = (const health_ipc_t *)in;
    health_ipc_t *i_out = (health_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_gimbal(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const gimbal_ipc_t *i_in = (const gimbal_ipc_t *)in;
    gimbal_ipc_t *i_out = (gimbal_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_ecfault(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const ec_fault_ipc_t *i_in = (const ec_fault_ipc_t *)in;
    ec_fault_ipc_t *i_out = (ec_fault_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_motor(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const motor_ipc_t *i_in = (const motor_ipc_t *)in;
    motor_ipc_t *i_out = (motor_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}
int convert_spi(const void *in, void *out) {
    if (!in || !out) return (int)CONVERT_ERR_NULL;
    
    const spi_ipc_t *i_in = (const spi_ipc_t *)in;
    spi_ipc_t *i_out = (spi_ipc_t *)out;

    *i_out = *i_in;
    return (int)CONVERT_OK;
}