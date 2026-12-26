#include <Arduino.h>
#ifndef ACC_H
#define ACC_H
#include <stdbool.h>
#include <stdint.h>


typedef enum { WAITING, CLEAR_ROAD, BRAKE, FAULT } Safety;
typedef enum { IDLE, CRUISE, FOLLOW } Motion;
typedef struct {
    Safety safety;
    Motion motion;
    int speed;
    bool rain;
} Controller;
typedef struct {
    uint32_t time_ms;
    int cm;
    bool seen;
} Sample;

void step_acc(Controller *c, Sample s, uint32_t now, bool run, bool mode);
void start_tasks(void);
void trigger_ping(void);
bool button_event(int pin);
void lamps(int green, int amber, int red);
void dashboard(Controller c, int cm);

#endif



static Safety supervise(Safety old, Sample s, uint32_t now, bool reset) {
    if (!s.seen) return now > 250 ? FAULT : WAITING;
    if (now - s.time_ms > 250 || s.cm < 2 || s.cm > 400) return FAULT;
    if (s.cm <= 35) return BRAKE;
    if ((old == BRAKE || old == FAULT) && !(reset && s.cm >= 50)) return old;
    return CLEAR_ROAD;
}

void step_acc(Controller *c, Sample s, uint32_t now, bool run, bool mode) {
    Safety previous = c->safety;
    c->safety = supervise(previous, s, now, run);
    if (mode) c->rain = !c->rain;
    if (c->safety != CLEAR_ROAD || previous == BRAKE || previous == FAULT) {
        c->motion = IDLE;
        c->speed = 0;
        return; // A reset must never double as a start.
    }
    if (run) {
        if (c->motion != IDLE) c->motion = IDLE;
        else if (s.cm >= 50) c->motion = CRUISE;
    }
    if (c->motion == IDLE) {
        c->speed = 0;
        return;
    }
    const int gap = c->rain ? 160 : 120;
    const int limit = c->rain ? 60 : 90;
    if (s.cm < gap) c->motion = FOLLOW;
    if (s.cm >= gap + 10) c->motion = CRUISE;

    int target = limit;
    if (c->motion == FOLLOW && s.cm < gap)
        target = limit * (s.cm - 35) / (gap - 35);
    int delta = target - c->speed;
    c->speed += delta > 1 ? 1 : (delta < -3 ? -3 : delta);
}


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

#include <Arduino.h>
#include <Wire.h>



// PCF8574 at 0x27. Write one LCD byte as two four-bit transfers.
static void lcdByte(uint8_t value, uint8_t rs) {
  Wire.beginTransmission(0x27);
  for (int shift = 4; shift >= 0; shift -= 4) {
    uint8_t bits = ((value >> shift) << 4) | 8 | rs;
    Wire.write(bits | 4);
    Wire.write(bits);
  }
  Wire.endTransmission();
  delayMicroseconds(50);
}

static void lcdInit() {
  Wire.begin(21, 22);
  delay(50);
  for (uint8_t v : {0x30, 0x30, 0x30, 0x20}) {
    Wire.beginTransmission(0x27);
    Wire.write(v | 12);
    Wire.write(v | 8);
    Wire.endTransmission();
    delay(5);
  }
  lcdByte(0x28, 0);
  lcdByte(0x0C, 0);
  lcdByte(0x01, 0);
  delay(3);
  lcdByte(0x06, 0);
}

static void row(int n, const char *str) {
  static const uint8_t addr[] = {0x80, 0xC0, 0x94, 0xD4};
  static char previous[4][21];
  if (!strncmp(previous[n], str, 20)) return;
  snprintf(previous[n], 21, "%.20s", str);
  lcdByte(addr[n], 0);
  for (int i = 0; i < 20; ++i) lcdByte(*str ? *str++ : ' ', 1);
}

void trigger_ping(void) {
  digitalWrite(19, HIGH);
  delayMicroseconds(10);
  digitalWrite(19, LOW);
}

bool button_event(int pin) {
  static uint8_t history[2];
  static bool held[2];
  int i = pin == 25 ? 0 : 1;
  history[i] = ((history[i] << 1) | (digitalRead(pin) == LOW)) & 3;
  if (!history[i]) held[i] = false;
  if (history[i] != 3 || held[i]) return false;
  held[i] = true;
  return true;
}

void lamps(int green, int amber, int red) {
  digitalWrite(27, green);
  digitalWrite(14, amber);
  digitalWrite(13, red);
}

void dashboard(Controller c, int cm) {
  const char *state = c.safety == WAITING ? "WAIT" :
                      c.safety == FAULT ? "FAULT" :
                      c.safety == BRAKE ? "BRAKE" :
                      c.motion == CRUISE ? "CRUISE" :
                      c.motion == FOLLOW ? "FOLLOW" : "READY";
  char line[24];
  snprintf(line, sizeof line, "ACC  %-6s  %s", state, c.rain ? "RAIN" : "DRY");
  row(0, line);
  snprintf(line, sizeof line, "Speed %2d / %d km/h", c.speed, c.rain ? 60 : 90);
  row(1, line);
  snprintf(line, sizeof line, "Range %3d cm  G%3d", cm, c.rain ? 160 : 120);
  row(2, cm ? line : "No range data");
  row(3, c.safety == WAITING ? "Reading sensor..." :
         c.safety != CLEAR_ROAD ? (cm >= 50 ? "A: reset brake" : "STOP / clear path") :
         c.motion != IDLE ? "A:stop   B:mode" :
         cm < 50 ? "Need 50 cm to start" : "A:start  B:mode");
}

void setup() {
  pinMode(18, INPUT);
  for (int pin : {19, 27, 14, 13}) pinMode(pin, OUTPUT);
  pinMode(25, INPUT_PULLUP);
  pinMode(26, INPUT_PULLUP);
  lcdInit();
  attachInterrupt(18, echo_edge, CHANGE);
  start_tasks();
}

void loop() {
  delay(1000);
}
