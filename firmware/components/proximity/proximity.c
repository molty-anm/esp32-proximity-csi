#include "proximity.h"

#include <math.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "proximity";
static QueueHandle_t s_decision_queue = NULL;
static TaskHandle_t s_proximity_task = NULL;

static void proximity_task(void *arg)
{
    QueueHandle_t input = (QueueHandle_t)arg;
    proximity_decision_t decision;

    while (true) {
        if (xQueueReceive(input, &decision.processed, portMAX_DELAY) == pdTRUE) {
            float amplitude = decision.processed.amplitude;
            float phase = decision.processed.phase;
            float normalized = fmaxf(0.0f, 1.0f - (amplitude / 80.0f));
            decision.distance_cm = normalized * 300.0f + 20.0f;
            decision.confidence = fminf(1.0f, amplitude / 60.0f + (phase / 10.0f));
            if (s_decision_queue) {
                xQueueSend(s_decision_queue, &decision, 0);
            }
        }
    }
}

esp_err_t proximity_init(QueueHandle_t input_queue)
{
    if (input_queue == NULL) {
        ESP_LOGE(TAG, "Processed CSI queue is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    if (s_decision_queue == NULL) {
        s_decision_queue = xQueueCreate(64, sizeof(proximity_decision_t));
        if (s_decision_queue == NULL) {
            ESP_LOGE(TAG, "Failed to create proximity decision queue");
            return ESP_ERR_NO_MEM;
        }
    }

    if (s_proximity_task == NULL) {
        BaseType_t ok = xTaskCreate(proximity_task,
                                     "proximity",
                                     4096,
                                     input_queue,
                                     tskIDLE_PRIORITY + 2,
                                     &s_proximity_task);
        if (ok != pdPASS) {
            ESP_LOGE(TAG, "Failed to create proximity task");
            return ESP_FAIL;
        }
    }

    return ESP_OK;
}

QueueHandle_t proximity_get_queue(void)
{
    return s_decision_queue;
}
