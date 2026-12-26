#include "acc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_attr.h"

static portMUX_TYPE edge_lock = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t rising_us;
static volatile bool rising_seen;
static volatile Sample latest;
static SemaphoreHandle_t display_lock;
static Controller shown;
static int distance_cm;

static uint32_t clock_ms(void) {
    return (uint32_t)(esp_timer_get_time() / 1000);
}

// Measure both ECHO edges without making the control task wait for a pulse.
void IRAM_ATTR echo_edge(void) {
    int64_t stamp = esp_timer_get_time();
    uint32_t us = (uint32_t)stamp;
    portENTER_CRITICAL_ISR(&edge_lock);
    if (gpio_get_level(GPIO_NUM_18)) {
        rising_us = us;
        rising_seen = true;
    } else if (rising_seen) {
        uint32_t width = us - rising_us;
        latest.cm = width > 24000 ? 0 : (int)((width + 29) / 58);
        latest.time_ms = (uint32_t)(stamp / 1000);
        latest.seen = true;
        rising_seen = false;
    }
    portEXIT_CRITICAL_ISR(&edge_lock);
}

static void ping_task(void *arg) {
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        trigger_ping();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(80));
    }
}

static void control_task(void *arg) {
    (void)arg;
    Controller c = {WAITING, IDLE, 0, false};
    TickType_t last = xTaskGetTickCount();
    uint32_t boot = clock_ms();
    for (;;) {
        portENTER_CRITICAL(&edge_lock);
        Sample s = {latest.time_ms, latest.cm, latest.seen};
        portEXIT_CRITICAL(&edge_lock);
        uint32_t now = clock_ms();
        step_acc(&c, s, s.seen ? now : now - boot, button_event(25), button_event(26));
        lamps(c.motion == CRUISE, c.motion == FOLLOW,
              c.safety == BRAKE || c.safety == FAULT);
        xSemaphoreTake(display_lock, portMAX_DELAY);
        shown = c;
        distance_cm = c.safety == FAULT ? 0 : s.cm;
        xSemaphoreGive(display_lock);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(20));
    }
}

static void lcd_task(void *arg) {
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        xSemaphoreTake(display_lock, portMAX_DELAY);
        Controller c = shown;
        int cm = distance_cm;
        xSemaphoreGive(display_lock);
        dashboard(c, cm);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(250));
    }
}

void start_tasks(void) {
    display_lock = xSemaphoreCreateMutex();
    if (!display_lock ||
        xTaskCreatePinnedToCore(control_task, "acc", 3072, NULL, 3, NULL, 1) != pdPASS ||
        xTaskCreatePinnedToCore(ping_task, "ping", 2048, NULL, 2, NULL, 1) != pdPASS ||
        xTaskCreatePinnedToCore(lcd_task, "lcd", 4096, NULL, 1, NULL, 1) != pdPASS) {
        abort();
    }
}
