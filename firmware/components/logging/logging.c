#include "logging.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "proximity_log";
static TaskHandle_t s_logging_task = NULL;

static void logging_task(void *arg)
{
    QueueHandle_t proximity_queue = (QueueHandle_t)arg;
    proximity_decision_t decision;

    while (true) {
        if (xQueueReceive(proximity_queue, &decision, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI(TAG,
                     "Distance=%.1f cm | Confidence=%.2f | amplitude=%.2f",
                     decision.distance_cm,
                     decision.confidence,
                     decision.processed.amplitude);
        }
    }
}

esp_err_t logging_init(QueueHandle_t proximity_queue)
{
    if (proximity_queue == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_logging_task == NULL) {
        BaseType_t ok = xTaskCreate(logging_task,
                                     "proximity_logging",
                                     3072,
                                     proximity_queue,
                                     tskIDLE_PRIORITY,
                                     &s_logging_task);
        if (ok != pdPASS) {
            return ESP_FAIL;
        }
    }

    return ESP_OK;
}
