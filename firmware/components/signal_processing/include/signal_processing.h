#pragma once

#include "csi_capture.h"
#include "esp_err.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    csi_report_t original;
    float amplitude;
    float phase;
} processed_csi_t;

esp_err_t signal_processing_init(QueueHandle_t input_queue);
QueueHandle_t signal_processing_get_output_queue(void);

#ifdef __cplusplus
}
#endif
