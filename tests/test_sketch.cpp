// Runs the sketch itself against a pretend pipe, electrode, filter and ADS1115. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

#include "pipe_protection.ino"

uint32_t fakeMs = 0;
uint16_t fakeBatteryMv = 3900;
int32_t changed[256];

// ---------- The pretend circuit ----------

struct Soil {
  double pipeMv = -950, contactOhm = 30e3;
  double humMv = 0, humHz = 50;  // peak of the mains voltage on the pipe
} soil;
static int testLevel = LOW;
static double filtered = 0;  // the filter's voltage without hum, mV at the measuring point
static uint32_t filteredAt = 0;

static double wireMv() {
  const double test = testLevel == HIGH ? 1650 : -1650;
  return (-soil.pipeMv / soil.contactOhm + test / 20e6) / (1 / soil.contactOhm + 1 / 30e6 + 1 / 20e6);
}
static void letTimePass() {  // 100 nF and 20 M beside 10 M
  filtered = wireMv() / 3 + (filtered - wireMv() / 3) * exp(-static_cast<double>(fakeMs - filteredAt) / 667);
  filteredAt = fakeMs;
}
static int16_t convert(uint32_t startMs) {
  letTimePass();
  double mv = filtered;
  if (soil.humMv > 0) {  // what the filter leaves of the hum, averaged over the converter's 125 ms
    const double w = 2 * 3.14159265358979 * soil.humHz / 1000, left = soil.humMv / 3 / sqrt(1 + pow(w * 667, 2));
    mv += left * (cos(w * startMs) - cos(w * (startMs + 125))) / (w * 125);
  }
  const double c = mv / 0.0625;
  return static_cast<int16_t>(c > 26240 ? 26240 : c < -26240 ? -26240 : lround(c));  // the amplifier's end, 1.64 V
}

// ---------- The pretend ADS1115 ----------

static struct Chip {
  bool there = true, wrongConfig = false;
  bool clock = true, data = true, pullsLow = false;
  bool active = false, reading = false, acking = false, chosen = false;
  int bits = 0, position = 0;
  uint8_t shift = 0, pointer = 0;
  uint16_t config = 0x8583, result = 0;

  uint8_t out(int i) {
    const uint16_t r = pointer == 1 ? (wrongConfig ? 0x8583 : config | 0x8000) : result;
    return i == 0 ? r >> 8 : r & 0xFF;
  }
  void edge(bool newClock, bool newData) {
    if (clock && newClock && data != newData) {  // start or stop
      active = !newData;
      bits = 0, position = 0, reading = acking = chosen = false, pullsLow = false;
    } else if (active && !clock && newClock) {  // a bit is read
      if (!acking && !reading) shift = shift << 1 | newData;
      if (acking && reading && chosen && position > 0 && newData) reading = chosen = false;  // the master has enough
      bits++;
    } else if (active && clock && !newClock) {  // the wire may change
      pullsLow = false;
      if (acking) {
        acking = false, bits = 0;
        if (reading && chosen) send();
      } else if (bits == 8) {
        acking = true;
        if (reading) {
          position++;
        } else {
          take();
        }
      } else if (reading && chosen) {
        send();
      }
    }
    clock = newClock, data = newData;
  }
  void send() { pullsLow = !(out(position) >> (7 - bits) & 1); }
  void take() {
    if (position == 0) {
      chosen = there && shift >> 1 == 0x48;
      reading = chosen && shift & 1;
      pullsLow = chosen;
      position = reading ? 0 : 1;
      return;
    }
    pullsLow = chosen;
    if (!chosen) return;
    if (position == 1) pointer = shift;
    if (position == 2 && pointer == 1) config = shift << 8 | (config & 0xFF);
    if (position == 3 && pointer == 1) {
      config = (config & 0xFF00) | shift;
      if (config & 0x8000) result = static_cast<uint16_t>(convert(fakeMs));
    }
    position++;
  }
} chip;

static bool ours[2] = {true, true};  // whether the sketch lets go of the clock and data wires
static uint8_t levels[8], modes[8];
static void changedPin(uint8_t pin) {
  if (pin == PIN_TEST && modes[pin] == OUTPUT && levels[pin] != testLevel) {
    letTimePass();
    testLevel = levels[pin];
  }
  if (pin == PIN_CLOCK || pin == PIN_DATA) {
    ours[pin == PIN_DATA] = modes[pin] != OUTPUT || levels[pin] == HIGH;
    chip.edge(ours[0], ours[1]);
  }
}
void pinMode(uint8_t pin, uint8_t mode) { modes[pin] = mode, changedPin(pin); }
void digitalWrite(uint8_t pin, uint8_t level) { levels[pin] = level, changedPin(pin); }
int digitalRead(uint8_t pin) { return pin == PIN_DATA && (chip.pullsLow || !ours[1]) ? LOW : HIGH; }

// ---------- Checks ----------

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static sensorlink::Report report() {
  sensorlink::Report r;
  measure(r, 25);
  CHECK(testLevel == HIGH);  // the pin rests HIGH
  return r;
}
// Sleeps until the sketch wants to report, at most so many minutes. Returns the minutes, or -1.
static int sleepUntilNews(int minutes) {
  for (int i = 0; i < minutes * 30; i++) {
    delay(2000);
    if (reportNow()) return (i + 1) / 30;
  }
  return -1;
}
static int32_t value(const sensorlink::Report& r, uint8_t code) { return r.values.get(code, -99999); }

int main() {
  using namespace sensorlink;
  for (int32_t& c : changed) c = kSame;
  setup();
  Report r = report();
  CHECK(r.values.count == 3 && r.values.list[0].code == kPipePotential);
  CHECK(std::abs(value(r, kPipePotential) + 950) <= 1 && value(r, kAlarm) == 0 && value(r, kSensorFault) == 0);
  reported(true);
  CHECK(sleepUntilNews(120) == -1);

  // 15 V AC from a power line, at every moment of the mains wave
  for (double hz : {50.0, 60.0, 49.8}) {
    for (int i = 0; i < 40; i++) {
      soil.humMv = 21200, soil.humHz = hz;
      delay(600007 + i);
      r = report();
      CHECK(std::abs(value(r, kPipePotential) + 950) <= 3 && value(r, kSensorFault) == 0);
    }
  }
  soil.humMv = 0;
  delay(700000);
  report(), reported(true);

  // The protection fails: a warning after half an hour, seen within the next look
  soil.pipeMv = -600;
  const int after = sleepUntilNews(120);
  CHECK(after >= 30 && after <= 51);
  r = report();
  CHECK(value(r, kAlarm) == 1 && std::abs(value(r, kPipePotential) + 600) <= 1);
  reported(false);
  CHECK(reportNow());  // not heard: again
  reported(true);
  CHECK(!reportNow());

  // The electrode dries out in the middle of the warning: a fault, no all-clear, and no endless reports
  soil.contactOhm = 2e6;
  CHECK(sleepUntilNews(60) >= 0);
  r = report();
  CHECK(value(r, kSensorFault) == 1 && r.values.count == 1);
  reported(true);
  CHECK(sleepUntilNews(120) == -1);
  soil.contactOhm = 30e3;
  CHECK(sleepUntilNews(30) >= 0);
  r = report();
  CHECK(value(r, kSensorFault) == 0 && value(r, kAlarm) == 1);
  reported(true);
  soil.pipeMv = -1000;
  CHECK(sleepUntilNews(30) >= 0);
  CHECK(value(report(), kAlarm) == 0);
  reported(true);

  // Too much, once the engineer has set that limit, and the correction
  soil.pipeMv = -1500;
  CHECK(sleepUntilNews(120) == -1);
  changed[kOverprotectedMv] = -1200, changed[kOffset] = 7;
  CHECK(sleepUntilNews(120) >= 0);
  r = report();
  CHECK(value(r, kAlarm) == 1 && std::abs(value(r, kPipePotential) + 1493) <= 1);
  reported(true);

  // A broken wire, a chip that is gone, and one that lost its settings
  soil.contactOhm = 1e12;
  CHECK(sleepUntilNews(60) >= 0 && value(report(), kSensorFault) == 1);
  reported(true);
  soil.contactOhm = 30e3;
  CHECK(sleepUntilNews(60) >= 0);
  report(), reported(true);
  chip.there = false;
  CHECK(sleepUntilNews(60) >= 0);
  r = report();
  CHECK(value(r, kSensorFault) == 1 && value(r, kPipePotential) == -99999);
  reported(true);
  chip.there = true;
  CHECK(sleepUntilNews(60) >= 0);
  report(), reported(true);
  chip.wrongConfig = true;
  CHECK(sleepUntilNews(60) >= 0 && value(report(), kSensorFault) == 1);
  chip.wrongConfig = false;

  // An empty battery: it leaves the pipe alone
  delay(700000);
  report(), reported(true);
  fakeBatteryMv = 3200;
  const uint32_t last = lookedAt;
  soil.pipeMv = 0;
  CHECK(sleepUntilNews(300) == -1 && lookedAt != last);

  if (failures == 0) std::printf("All sketch checks passed\n");
  return failures ? 1 : 0;
}
