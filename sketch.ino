#include <Arduino.h>
#include <Wire.h>
#include <esp_arduino_version.h>
#include "sorter.h"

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


static bool pressed(int pin) {
  static uint8_t recent[2];
  static bool held[2];
  int i = pin == 25 ? 0 : 1;
  recent[i] = ((recent[i] << 1) | (digitalRead(pin) == LOW)) & 7;
  if (!recent[i]) held[i] = false;
  if (recent[i] != 7 || held[i]) return false;
  held[i] = true;
  return true;
}

Events read_panel(void) {
  Events e;
  e.input = measure_item(analogRead(34), analogRead(35));
  e.load = pressed(25);
  e.reset = pressed(26);
  e.stop = false;
  return e;
}

static void move_gate(int pin, int pulse_us) {
  uint32_t duty = (pulse_us * 65535u + 10000u) / 20000u;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(pin - 18, duty);
#endif
}

void actuate(const Sorter *s) {
  bool gate = !s->stopped && s->phase == DIVERT;
  bool belt = !s->stopped && (s->phase == TRAVEL || (gate && s->lane == STRAIGHT_BIN));
  digitalWrite(14, belt);
  digitalWrite(13, s->stopped);
  static int previous = -1;
  int selected = gate ? (int)s->lane : (int)STRAIGHT_BIN;
  if (previous != selected) {
    move_gate(18, selected == LEFT_BIN ? 600 : 1500);
    move_gate(19, selected == RIGHT_BIN ? 2400 : 1500);
    previous = selected;
  }
}

void render_panel(const Sorter *s, uint32_t age) {
  const char *path = s->lane == LEFT_BIN ? "LEFT" : s->lane == RIGHT_BIN ? "RIGHT" : "PASS";
  char buf[32];
  snprintf(buf, sizeof buf, "%-5s %2umm > %s", s->item.blue ? "BLUE" : "RED",
           (unsigned)s->item.mm, path);
  row(0, s->stopped ? "!! EMERGENCY STOP !!" : buf);
  if (s->stopped) row(1, "Release X, press R");
  else if (s->phase == READY) row(1, "READY    A: load");
  else if (s->phase == TRAVEL) {
    strcpy(buf, "[..................]");
    buf[1 + (age < BELT_MS ? age * 18 / BELT_MS : 17)] = '#';
    row(1, buf);
  } else row(1, s->phase == DIVERT ? "SORTING..." : "RETURNING...");
  snprintf(buf, sizeof buf, "L:%03lu R:%03lu S:%03lu",
           (unsigned long)(s->count[0] % 1000), (unsigned long)(s->count[1] % 1000),
           (unsigned long)(s->count[2] % 1000));
  row(2, buf);
  snprintf(buf, sizeof buf, "TOTAL %lu", (unsigned long)(s->count[0]+s->count[1]+s->count[2]));
  row(3, buf);
}

void setup() {
  for (int p : {25, 26, 27}) pinMode(p, INPUT_PULLUP);
  for (int p : {13, 14}) pinMode(p, OUTPUT);
  analogReadResolution(12);
  for (int p : {18, 19}) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(p, 50, 16);
#else
    ledcSetup(p - 18, 50, 16);
    ledcAttachPin(p, p - 18);
#endif
    move_gate(p, 1500);
  }
  lcdInit();
  attachInterrupt(27, stop_irq, FALLING);
  start_line();
}

void loop() { delay(1000); }
