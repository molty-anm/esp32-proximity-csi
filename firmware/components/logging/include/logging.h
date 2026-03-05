#pragma once

#include "proximity.h"
#include "esp_err.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t logging_init(QueueHandle_t proximity_queue);

#ifdef __cplusplus
}
#endif
