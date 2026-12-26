#include <Arduino.h>
#include <Wire.h>
#include "acc.h"
extern "C" void echo_edge(void);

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
