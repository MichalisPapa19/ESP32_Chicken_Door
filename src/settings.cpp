#include "settings.h"

namespace {

constexpr char kNsDoor[]  = "door";
constexpr char kNsClock[] = "clock";

constexpr char kKeyOpen[]     = "open";
constexpr char kKeyClose[]    = "close";
constexpr char kKeyTravel[]   = "travelF";
constexpr char kKeySpeed[]    = "speed";
constexpr char kKeyInvert[]   = "inv";
constexpr char kKeyPosition[] = "pos";
constexpr char kKeyEpoch[]    = "epoch";

constexpr bool kReadOnly  = true;
constexpr bool kReadWrite = false;

/// Τιμές από παλιότερο firmware μπορεί να είναι εκτός των σημερινών ορίων.
float clampTo(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

}  // namespace

Settings SettingsStore::load() {
  const Settings defaults;
  Settings s;
  prefs_.begin(kNsDoor, kReadOnly);
  s.openMinute      = prefs_.getInt(kKeyOpen, defaults.openMinute);
  s.closeMinute     = prefs_.getInt(kKeyClose, defaults.closeMinute);
  s.travelMm        = prefs_.getFloat(kKeyTravel, defaults.travelMm);
  s.speedMmS        = prefs_.getFloat(kKeySpeed, defaults.speedMmS);
  s.invertDirection = prefs_.getBool(kKeyInvert, defaults.invertDirection);
  prefs_.end();

  s.speedMmS = clampTo(s.speedMmS, config::kSpeedMinMmS, config::kSpeedMaxMmS);
  return s;
}

void SettingsStore::save(const Settings& s) {
  prefs_.begin(kNsDoor, kReadWrite);
  prefs_.putInt(kKeyOpen, s.openMinute);
  prefs_.putInt(kKeyClose, s.closeMinute);
  prefs_.putFloat(kKeyTravel, s.travelMm);
  prefs_.putFloat(kKeySpeed, s.speedMmS);
  prefs_.putBool(kKeyInvert, s.invertDirection);
  prefs_.end();
}

int32_t SettingsStore::loadPosition() {
  prefs_.begin(kNsDoor, kReadOnly);
  const int32_t steps = prefs_.getInt(kKeyPosition, 0);
  prefs_.end();
  return steps;
}

void SettingsStore::savePosition(int32_t steps) {
  prefs_.begin(kNsDoor, kReadWrite);
  prefs_.putInt(kKeyPosition, steps);
  prefs_.end();
}

uint32_t SettingsStore::loadClockEpoch() {
  prefs_.begin(kNsClock, kReadOnly);
  const uint32_t epoch = prefs_.getULong(kKeyEpoch, 0);
  prefs_.end();
  return epoch;
}

void SettingsStore::saveClockEpoch(uint32_t epoch) {
  prefs_.begin(kNsClock, kReadWrite);
  prefs_.putULong(kKeyEpoch, epoch);
  prefs_.end();
}
