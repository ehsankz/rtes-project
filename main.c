#include "sorter.h"
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_attr.h"
#include "esp_timer.h"
#include "driver/gpio.h"

static portMUX_TYPE stop_lock = portMUX_INITIALIZER_UNLOCKED;
static volatile bool stop_pending;
static SemaphoreHandle_t snapshot_lock;
static Sorter snapshot;

void IRAM_ATTR stop_irq(void) {
    portENTER_CRITICAL_ISR(&stop_lock);
    stop_pending = true;
    portEXIT_CRITICAL_ISR(&stop_lock);
}

static uint32_t line_ms(void) {
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void control_task(void *arg) {
    (void)arg;
    Sorter line = {READY, LEFT_BIN, {10, false}, 0, {0, 0, 0}, false};
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        Events e = read_panel();
        portENTER_CRITICAL(&stop_lock);
        e.stop = stop_pending || !gpio_get_level(GPIO_NUM_27);
        stop_pending = false;
        portEXIT_CRITICAL(&stop_lock);
        advance(&line, e, line_ms());
        actuate(&line);
        xSemaphoreTake(snapshot_lock, portMAX_DELAY);
        snapshot = line;
        xSemaphoreGive(snapshot_lock);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(10));
    }
}

static void display_task(void *arg) {
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        xSemaphoreTake(snapshot_lock, portMAX_DELAY);
        Sorter current = snapshot;
        xSemaphoreGive(snapshot_lock);
        render_panel(&current, line_ms() - current.since);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(100));
    }
}

void start_line(void) {
    snapshot_lock = xSemaphoreCreateMutex();
    if (!snapshot_lock ||
        xTaskCreatePinnedToCore(control_task, "line", 4096, NULL, 3, NULL, 1) != pdPASS ||
        xTaskCreatePinnedToCore(display_task, "panel", 4096, NULL, 1, NULL, 1) != pdPASS)
        abort();
}
