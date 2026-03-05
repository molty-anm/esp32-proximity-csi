// SPDX-FileCopyrightText: 2026 Antonio & Molty
// SPDX-License-Identifier: Apache-2.0

#include "csi_logic.h"

#include <math.h>
#include <string.h>

static float clamp_confidence(float delta_ratio, float phase_variance)
{
    float normalized_amp = fminf(fabsf(delta_ratio) / 0.4f, 1.0f);
    float normalized_phase = fminf(phase_variance / 0.3f, 1.0f);
    return fminf((normalized_amp + normalized_phase) / 2.0f + 0.1f, 1.0f);
}

static void reset_antenna_deltas(csi_logic_state_t *state)
{
    for (size_t i = 0; i < CSI_LOGIC_MAX_ANTENNAS; ++i) {
        state->antenna_delta[i] = 0.0f;
    }
}

void csi_logic_state_init(csi_logic_state_t *state, const csi_logic_config_t *config)
{
    if (!state || !config) {
        return;
    }

    state->config = *config;
    state->amplitude_baseline = 0.0f;
    state->baseline_accum = 0.0f;
    state->collected_frames = 0;
    state->baseline_ready = false;
    reset_antenna_deltas(state);
    state->last_decision_ms = 0;
    state->last_log_ms = 0;
}

bool csi_logic_process_observation(csi_logic_state_t *state,
                                   const csi_logic_observation_t *obs,
                                   uint32_t now_ms,
                                   csi_logic_result_t *output)
{
    if (!state || !obs || !output) {
        return false;
    }

    memset(output, 0, sizeof(*output));

    if (state->collected_frames < state->config.baseline_frames) {
        state->baseline_accum += obs->mean_amp;
        state->collected_frames++;
        if (state->collected_frames >= state->config.baseline_frames) {
            state->amplitude_baseline = state->baseline_accum / (float)state->config.baseline_frames;
            state->baseline_ready = true;
        }
        output->baseline_calibrated = state->baseline_ready;
        output->amplitude_baseline = state->amplitude_baseline;
        return state->baseline_ready;
    }

    output->baseline_calibrated = true;
    output->amplitude_baseline = state->amplitude_baseline;

    float delta = obs->mean_amp - state->amplitude_baseline;
    float ratio = delta / (state->amplitude_baseline + 1e-3f);
    output->mean_amp = obs->mean_amp;
    output->delta_ratio = ratio;
    output->phase_variance = obs->phase_variance;
    output->confidence = clamp_confidence(ratio, obs->phase_variance);

    if (obs->antenna >= 0 && obs->antenna < CSI_LOGIC_MAX_ANTENNAS) {
        state->antenna_delta[obs->antenna] = ratio;
    }

    if (state->config.enable_logging && state->config.log_period_ms > 0) {
        uint32_t diff = now_ms - state->last_log_ms;
        if (state->last_log_ms == 0 || diff >= state->config.log_period_ms) {
            output->log_frame = true;
            state->last_log_ms = now_ms;
        }
    }

    output->proximity_alert = fabsf(ratio) > state->config.alert_threshold;

    bool allow_decision = state->last_decision_ms == 0 ||
                          (state->config.control_cooldown_ms == 0) ||
                          (now_ms - state->last_decision_ms >= state->config.control_cooldown_ms);

    if (allow_decision) {
        bool notified = false;
        csi_command_t command = CSI_COMMAND_NONE;
        float left_delta = state->antenna_delta[0];
        float right_delta = state->antenna_delta[1];

        if (ratio <= -0.20f && obs->phase_variance > 0.15f && output->confidence >= 0.7f) {
            command = CSI_COMMAND_STOP;
            notified = true;
        } else if (ratio <= -0.10f && ratio > -0.20f && output->confidence >= 0.5f) {
            command = CSI_COMMAND_HOLD;
            notified = true;
        } else if (left_delta - right_delta > 0.10f && output->confidence >= 0.6f) {
            command = CSI_COMMAND_AVOID_RIGHT;
            notified = true;
        } else if (right_delta - left_delta > 0.10f && output->confidence >= 0.6f) {
            command = CSI_COMMAND_AVOID_LEFT;
            notified = true;
        }

        if (!notified && fabsf(ratio) <= 0.05f && output->confidence < 0.4f) {
            command = CSI_COMMAND_MOVE_FORWARD;
            notified = true;
        }

        output->command = command;
        state->last_decision_ms = now_ms;
    }

    return true;
}
