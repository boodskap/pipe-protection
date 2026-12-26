// Stands in for the shared sensor_node.h: settings, a battery, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t fakeBatteryMv;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
extern int32_t changed[256];  // settings that a test has changed, or kSame
constexpr int32_t kSame = INT32_MIN;
inline int32_t setting(uint8_t code) {
  if (changed[code] != kSame) return changed[code];
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) if (i.code == code) return i.value;
  return 0;
}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
#define LOG(...) do {} while (0)
