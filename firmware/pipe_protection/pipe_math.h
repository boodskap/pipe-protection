// Arithmetic and rules of the pipe protection probe. It uses no Arduino code, so it can also be
// tested on a computer.
//
// The circuit: the pipe is joined to the middle of the 3.3 V supply. The reference electrode's wire
// goes to two chains of 10 megohm resistors:
//   20 M to the measuring point, and from there 10 M to the middle of the supply
//   20 M to pin D0, which is HIGH or LOW. This is the test current of about 0.08 uA
// The electrode's reading with D0 HIGH and with D0 LOW differ by what the test current causes in the
// electrode, the soil and the wires. Their mean is the reading without it.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace pipe {

constexpr float kTestOhm = 20e6f;     // from D0 to the electrode's wire
constexpr float kDividerOhm = 30e6f;  // from the electrode's wire to the middle of the supply
constexpr float kDivider = 3;         // the measuring point sees a third
constexpr float kInputOhm = kTestOhm * kDividerOhm / (kTestOhm + kDividerOhm);  // 12 M in all
constexpr float kSupplyMv = 3300;
constexpr float kMvPerCount = 0.0625f;  // the converter, set to +-2.048 V

constexpr float kLongestMv = 4500;       // beyond this the amplifier may be at its end
constexpr float kWorstContactOhm = 5e5f;  // a dry electrode or a broken wire has more
constexpr int32_t kBackMv = 10;          // a warning ends this far inside the limit

// Millivolts of the pipe against the electrode, from the mean of the converter's counts. The converter
// measures the electrode against the pipe, so the sign turns.
inline float inputMv(float counts) { return -counts * kMvPerCount * kDivider; }

struct Look {
  bool good;          // the reading can be believed
  int32_t mv;         // the pipe against the electrode
  float contactOhm;   // electrode, soil, wires and the two 10 k resistors, or -1 for no contact at all
};

// From three means: D0 HIGH, then LOW, then HIGH again, so that a steady drift cancels out.
inline Look judge(float highCounts, float lowCounts, float highAgainCounts) {
  const float a = inputMv(highCounts), low = inputMv(lowCounts), b = inputMv(highAgainCounts);
  const float high = (a + b) / 2;
  Look out = {false, 0, -1};
  const float perOhm = kSupplyMv / kTestOhm;
  // With D0 HIGH the electrode's wire is higher, so the pipe reads lower against it.
  float loaded = (low - high) / perOhm;  // the contact with our 12 M beside it
  if (loaded < 0) loaded = 0;            // the soil's voltage moved more than the test current shows
  if (loaded < 0.9f * kInputOhm) out.contactOhm = loaded / (1 - loaded / kInputOhm);
  const bool inRange = fabsf(a) < kLongestMv && fabsf(low) < kLongestMv && fabsf(b) < kLongestMv;
  out.good = inRange && out.contactOhm >= 0 && out.contactOhm <= kWorstContactOhm;
  // Our own 12 M load the electrode a little. That is put right here.
  if (out.good) out.mv = static_cast<int32_t>(lroundf((high + low) / 2 * (1 + out.contactOhm / kInputOhm)));
  return out;
}

// Says yes once the pipe has stayed outside the limits for a while.
class ProtectionWatch {
 public:
  // overMv 0 means that there is no limit on that side.
  bool update(int32_t mv, int32_t protectedMv, int32_t overMv, uint32_t delayMs, uint32_t now) {
    const bool hasOver = overMv != 0 && overMv < protectedMv;
    // The way back must fit between two limits that are close together.
    int32_t back = kBackMv;
    if (hasOver && back > (protectedMv - overMv) / 4) back = (protectedMv - overMv) / 4;
    if (alarm_) {
      if (mv <= protectedMv - back && (!hasOver || mv >= overMv + back)) outside_ = alarm_ = false;
    } else if (mv <= protectedMv && (!hasOver || mv >= overMv)) {
      outside_ = false;
    } else {
      if (!outside_) since_ = now;
      outside_ = true;
      alarm_ = now - since_ >= delayMs;
    }
    return alarm_;
  }
  // Nothing can be measured. A warning stays until a good reading ends it, and the delay starts over.
  void unknown() { outside_ = alarm_; }
  bool alarm() const { return alarm_; }

 private:
  bool outside_ = false, alarm_ = false;
  uint32_t since_ = 0;
};

// Three bad looks in a row make a fault, and one good look ends it.
class FaultWatch {
 public:
  void update(bool good) { bad_ = good ? 0 : bad_ < 3 ? bad_ + 1 : 3; }
  bool fault() const { return bad_ >= 3; }

 private:
  uint8_t bad_ = 0;
};

}  // namespace pipe
