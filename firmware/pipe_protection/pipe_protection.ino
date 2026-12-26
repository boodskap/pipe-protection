// Solar pipe protection probe: Seeed XIAO nRF52840 + Wio-SX1262 + ADS1115 converter + MCP6042 amplifier.
// It measures the voltage between a buried steel pipe and a copper sulphate electrode in the soil
// beside it, and warns when the pipe's protection against rust is too weak or too strong. Sleeping,
// radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "ads1115.h"
#include "pipe_math.h"
#include "sensor_node.h"

// Sends the test current through 20 megohm. It rests HIGH, so that the resistor on the radio board
// takes nothing if the pin was not cut.
constexpr uint8_t PIN_TEST = D0;
constexpr uint8_t PIN_CLOCK = D6;  // SCL
constexpr uint8_t PIN_DATA = D7;   // SDA
constexpr int READINGS = 16;       // for one mean, about 2.5 seconds

Ads1115 converter(PIN_CLOCK, PIN_DATA);
pipe::ProtectionWatch watch;
pipe::FaultWatch faultWatch;

int32_t latestMv = 0;  // as last measured, with the correction
bool good = false;     // and whether it can be believed
bool haveLook = false;
uint32_t lookedAt = 0;
uint32_t testSince = 0;  // since when D0 has been HIGH

bool alarmTold = false, faultTold = false;  // as the receiver knows them
bool alarmSent = false, faultSent = false;  // as in the report on its way

void setTest(uint8_t level) {
  digitalWrite(PIN_TEST, level);
  delay(SETTLE_MS);
}

bool measurePipe(pipe::Look& out) {
  float high = 0, low = 0, highAgain = 0;
  const uint32_t rested = millis() - testSince;
  if (rested < SETTLE_MS) delay(SETTLE_MS - rested);
  bool answered = converter.mean(READINGS, high);
  if (answered) {
    setTest(LOW);
    answered = converter.mean(READINGS, low);
    setTest(HIGH);
    testSince = millis();
    answered = answered && converter.mean(READINGS, highAgain);
  }
  if (answered) out = pipe::judge(high, low, highAgain);
  return answered;
}

void look() {
  pipe::Look seen = {false, 0, -1};
  const bool answered = measurePipe(seen);
  lookedAt = millis();
  haveLook = true;
  good = answered && seen.good;
  faultWatch.update(good);
  if (!answered) LOG("The converter does not answer\n");
  else if (seen.contactOhm < 0) LOG("No contact between the electrode and the pipe\n");
  else LOG("Contact %ld kOhm, %s\n", lroundf(seen.contactOhm / 1000), good ? "good" : "no reading");
  if (good) {
    latestMv = seen.mv + setting(sensorlink::kOffset);
    watch.update(latestMv, setting(sensorlink::kProtectedMv), setting(sensorlink::kOverprotectedMv),
                 setting(sensorlink::kAlarmDelayMin) * 60000UL, lookedAt);
  } else if (faultWatch.fault()) {
    watch.unknown();
  }
}

// ---------- What every sensor product has to give ----------

void prepareSensor() {
  digitalWrite(PIN_TEST, HIGH);
  pinMode(PIN_TEST, OUTPUT);
  digitalWrite(PIN_TEST, HIGH);
  testSince = millis();
  converter.begin();
}

void measure(sensorlink::Report& report, float) {
  // A warning goes out with the look that caused it.
  if (!haveLook || millis() - lookedAt >= LOOK_EVERY_MS / 10) look();
  alarmSent = watch.alarm();
  faultSent = faultWatch.fault();
  // The receiver takes the first value as the main one.
  if (good) report.values.add(sensorlink::kPipePotential, latestMv);
  // While nothing can be measured, no all-clear is sent either.
  if (!faultSent) report.values.add(sensorlink::kAlarm, alarmSent);
  report.values.add(sensorlink::kSensorFault, faultSent);
}

// Asked every two seconds during sleep.
bool reportNow() {
  static bool tooEmpty = false;
  if (millis() - lookedAt >= LOOK_EVERY_MS) {
    tooEmpty = readBatteryMv() < BATTERY_STOP_MV;
    if (tooEmpty) lookedAt = millis();
    else look();
  }
  if (tooEmpty) return false;
  if (faultWatch.fault() != faultTold) return true;
  return !faultTold && watch.alarm() != alarmTold;  // a report with a fault says nothing about the pipe
}

void reported(bool delivered) {
  if (!delivered) return;
  if (!faultSent) alarmTold = alarmSent;
  faultTold = faultSent;
}

void setup() { beginNode(); }
void loop() { runNode(); }
