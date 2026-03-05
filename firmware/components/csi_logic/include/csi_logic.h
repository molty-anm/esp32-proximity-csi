// SPDX-FileCopyrightText: 2026 Antonio & Molty
// SPDX-License-Identifier: Apache-2.0

#ifndef CSI_LOGIC_H
#define CSI_LOGIC_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CSI_LOGIC_MAX_ANTENNAS 2

typedef enum {
    CSI_COMMAND_NONE = 0,
    CSI_COMMAND_STOP,
    CSI_COMMAND_HOLD,
    CSI_COMMAND_AVOID_LEFT,
    CSI_COMMAND_AVOID_RIGHT,
    CSI_COMMAND_MOVE_FORWARD,
} csi_command_t;

typedef struct {
    int baseline_frames;
    float alert_threshold;
    uint32_t control_cooldown_ms;
    uint32_t log_period_ms;
    bool enable_logging;
} csi_logic_config_t;

typedef struct {
    float mean_amp;
    float phase_variance;
    int antenna;
} csi_logic_observation_t;

typedef struct {
    csi_command_t command;
    float confidence;
    float delta_ratio;
    float phase_variance;
    float mean_amp;
    bool proximity_alert;
    bool log_frame;
    bool baseline_calibrated;
    float amplitude_baseline;
} csi_logic_result_t;

typedef struct {
    csi_logic_config_t config;
    float amplitude_baseline;
    float baseline_accum;
    int collected_frames;
    bool baseline_ready;
    float antenna_delta[CSI_LOGIC_MAX_ANTENNAS];
    uint32_t last_decision_ms;
    uint32_t last_log_ms;
} csi_logic_state_t;

void csi_logic_state_init(csi_logic_state_t *state, const csi_logic_config_t *config);

bool csi_logic_process_observation(csi_logic_state_t *state,
                                   const csi_logic_observation_t *obs,
                                   uint32_t now_ms,
                                   csi_logic_result_t *output);

#ifdef __cplusplus
}
#endif

#endif // CSI_LOGIC_H
