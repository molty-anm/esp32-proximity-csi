#pragma once

#include "signal_processing.h"
#include "esp_err.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    processed_csi_t processed;
    float distance_cm;
    float confidence;
} proximity_decision_t;

esp_err_t proximity_init(QueueHandle_t input_queue);
QueueHandle_t proximity_get_queue(void);

#ifdef __cplusplus
}
#endif
