// rasticrane_ledc.ino -- RASTICrane (ESP32-S3 SuperMini) servo driver using LEDC hardware PWM.
// No servo library. Each servo is commanded on its own, over USB serial (115200 baud):
//
//   B <deg>   base     (0..300)        S <deg>   shoulder (0..180)      E <deg>   elbow (0..180)
//   V <deg/s> slew speed (default 120) X         all servos limp (no pulses)
//   ?         print current/target     P         -> PONG (link check)
//
// You can type these straight into the Arduino Serial Monitor (Newline line ending) to jog by hand.
// Safety built in:
//   * no pulses at power-up: servos stay limp until each one gets its first command
//   * every command is clamped to SAFE_MIN..SAFE_MAX for that servo (set these after jogging)
//   * after the first command, each servo moves toward its target at most V deg/s (no jumps)
// Arduino IDE: board "ESP32S3 Dev Module" (or your SuperMini entry), Tools -> USB CDC On Boot: Enabled.
// Works with ESP32 Arduino core 2.x and 3.x.

#include <Arduino.h>

const int   PIN[3]      = {11, 10, 9};          // base, shoulder, elbow
const char  NAME[3]     = {'B', 'S', 'E'};
const float RANGE[3]    = {300.0, 180.0, 180.0};  // command span of each servo, deg
float       SAFE_MIN[3] = {0.0, 0.0, 0.0};        // tighten after you find the mechanical limits
float       SAFE_MAX[3] = {300.0, 180.0, 180.0};
const int   US_MIN = 500, US_MAX = 2500;          // pulse width at command 0 and at full range
const int   FREQ_HZ = 50, RES_BITS = 14;          // 20 ms period, 16384 steps (~1.2 us per step)

float current[3], target[3];
bool  active[3] = {false, false, false};
float slew_degPerS = 120.0;
unsigned long lastUpdate_ms = 0;
String line;

void pwmAttach(int i) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN[i], FREQ_HZ, RES_BITS);
#else
  ledcSetup(i, FREQ_HZ, RES_BITS);
  ledcAttachPin(PIN[i], i);
#endif
}

void pwmWrite(int i, uint32_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN[i], duty);
#else
  ledcWrite(i, duty);
#endif
}

void writeAngle(int i, float deg) {               // command -> pulse width -> duty
  float us = US_MIN + (US_MAX - US_MIN) * deg / RANGE[i];
  pwmWrite(i, (uint32_t)(us / 20000.0 * ((1 << RES_BITS) - 1) + 0.5));
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) {
    pwmAttach(i);
    pwmWrite(i, 0);                               // 0 duty = no pulse = servo limp
  }
}

void handle(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;
  char c = toupper(cmd[0]);
  float v = cmd.substring(1).toFloat();
  if (c == 'P') { Serial.println("PONG"); return; }
  if (c == 'V') { slew_degPerS = constrain(v, 5.0, 600.0); Serial.printf("OK V %.0f\n", slew_degPerS); return; }
  if (c == 'X') {
    for (int i = 0; i < 3; i++) { active[i] = false; pwmWrite(i, 0); }
    Serial.println("OK X (limp)");
    return;
  }
  if (c == '?') {
    for (int i = 0; i < 3; i++)
      Serial.printf("%c %s now %.1f target %.1f\n", NAME[i], active[i] ? "on " : "off", current[i], target[i]);
    return;
  }
  for (int i = 0; i < 3; i++) {
    if (c == NAME[i]) {
      float t = constrain(v, SAFE_MIN[i], SAFE_MAX[i]);
      target[i] = t;
      if (!active[i]) {                           // first command: position unknown, go directly
        current[i] = t;
        active[i] = true;
        writeAngle(i, t);
      }
      Serial.printf("OK %c %.2f\n", NAME[i], t);
      return;
    }
  }
  Serial.println("ERR use B/S/E <deg>, V, X, ?, P");
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n') { handle(line); line = ""; }
    else if (ch != '\r') line += ch;
  }
  unsigned long now = millis();
  if (now - lastUpdate_ms >= 10) {                // 100 Hz slew update
    float maxStep = slew_degPerS * (now - lastUpdate_ms) / 1000.0;
    lastUpdate_ms = now;
    for (int i = 0; i < 3; i++) {
      if (!active[i] || current[i] == target[i]) continue;
      float d = target[i] - current[i];
      current[i] += constrain(d, -maxStep, maxStep);
      writeAngle(i, current[i]);
    }
  }
}
