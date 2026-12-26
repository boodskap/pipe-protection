// Reads an ADS1115 converter, inputs A0 against A1. The radio uses the XIAO's usual I2C pins, so this
// speaks I2C on two others, slowly and in plain code. It needs a resistor of 4.7 to 10 kOhm from each
// of the two wires to 3V3, which the bought boards already have. Between readings the converter sleeps
// by itself.
#pragma once
#include <Arduino.h>

class Ads1115 {
 public:
  Ads1115(uint8_t clock, uint8_t data) : clock_(clock), data_(data) {}

  void begin() {
    release(data_);
    release(clock_);
    // If a restart cut off an answer, the chip still holds the data wire. Nine clocks free it.
    for (int i = 0; i < 9; i++) readBit();
    stop();
  }

  // The mean of many readings, in counts of 0.0625 mV. Returns false if the chip doesn't answer.
  bool mean(int readings, float& counts) {
    int32_t sum = 0;
    for (int i = 0; i < readings; i++) {
      int16_t one = 0;
      if (!read(one)) return false;
      sum += one;
    }
    counts = static_cast<float>(sum) / readings;
    return true;
  }

 private:
  static constexpr uint8_t kAddress = 0x48;  // ADDR joined to GND
  static constexpr uint8_t kResult = 0, kConfig = 1;
  // Start one reading of A0 - A1, +-2.048 V, 8 a second, comparator off
  static constexpr uint16_t kStart = 0x8503;

  bool read(int16_t& out) {
    start();
    const bool asked = write(kAddress << 1) && write(kConfig) && write(kStart >> 8) && write(kStart & 0xFF);
    stop();
    if (!asked) return false;
    // A reading takes 125 ms, or 139 ms with a slow chip. 155 ms puts the next one at another point of
    // the mains wave, so that 50 or 60 Hz hum from a power line nearby cancels out in the mean.
    delay(155);
    uint16_t config = 0, result = 0;
    if (!readRegister(kConfig, config) || !(config & 0x8000)) return false;  // not ready: something is wrong
    // The chip gives its settings back. Anything else is a disturbed wire, or not this chip.
    if ((config & 0x7FFF) != (kStart & 0x7FFF)) return false;
    if (!readRegister(kResult, result)) return false;
    out = static_cast<int16_t>(result);
    return true;
  }

  bool readRegister(uint8_t which, uint16_t& out) {
    start();
    const bool asked = write(kAddress << 1) && write(which);
    stop();
    if (!asked) return false;
    start();
    if (!write(kAddress << 1 | 1)) {
      stop();
      return false;
    }
    const uint8_t high = readByte(true);
    const uint8_t low = readByte(false);
    stop();
    out = static_cast<uint16_t>(high << 8 | low);
    return true;
  }

  // ---------- I2C: a wire is pulled to 0 V, or let go ----------

  void low(uint8_t pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    delayMicroseconds(5);
  }
  void release(uint8_t pin) {
    pinMode(pin, INPUT);
    delayMicroseconds(5);
  }
  void start() {
    release(data_);
    release(clock_);
    low(data_);
    low(clock_);
  }
  void stop() {
    low(data_);
    release(clock_);
    release(data_);
  }
  bool readBit() {
    release(data_);
    release(clock_);
    const bool bit = digitalRead(data_) == HIGH;
    low(clock_);
    return bit;
  }
  void writeBit(bool bit) {
    if (bit) release(data_);
    else low(data_);
    release(clock_);
    low(clock_);
  }
  // Returns whether the chip acknowledged it.
  bool write(uint8_t byte) {
    for (int i = 7; i >= 0; i--) writeBit(byte >> i & 1);
    return !readBit();
  }
  uint8_t readByte(bool more) {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) byte = byte << 1 | readBit();
    writeBit(!more);
    return byte;
  }

  uint8_t clock_, data_;
};
