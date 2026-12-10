#include "system_clock.h"

#include <sys/time.h>
#include <time.h>

#include "config.h"
#include "settings.h"

namespace {

constexpr uint32_t kGetTimeTimeoutMs = 10;

void setSystemTime(uint32_t epoch) {
  const timeval tv = {static_cast<time_t>(epoch), 0};
  settimeofday(&tv, nullptr);
}

}  // namespace

void SystemClock::begin() {
  setenv("TZ", config::kTimezone, 1);
  tzset();

  const uint32_t saved = store_.loadClockEpoch();
  if (saved > config::kMinValidEpoch) {
    setSystemTime(saved + config::kRestoreEpochOffsetS);
    approximate_ = true;
  }
}

void SystemClock::update(bool flashWriteAllowed) { persist(false, flashWriteAllowed); }

bool SystemClock::setFromEpoch(uint32_t epoch, bool flashWriteAllowed) {
  if (epoch <= config::kMinValidEpoch) return false;
  setSystemTime(epoch);
  approximate_ = false;
  persist(true, flashWriteAllowed);
  return true;
}

bool SystemClock::minuteOfDay(int& out) const {
  tm local;
  if (!getLocalTime(&local, kGetTimeTimeoutMs)) return false;
  out = local.tm_hour * 60 + local.tm_min;
  return true;
}

String SystemClock::nowText() const {
  tm local;
  if (!getLocalTime(&local, kGetTimeTimeoutMs)) return "χωρίς ώρα";
  char buf[24];
  strftime(buf, sizeof buf, "%d/%m %H:%M", &local);
  return String(buf);
}

void SystemClock::persist(bool force, bool flashWriteAllowed) {
  if (!flashWriteAllowed) return;
  if (!force && millis() - lastSaveMs_ < config::kClockSaveIntervalMs) return;
  lastSaveMs_ = millis();

  const time_t now = time(nullptr);
  if (now < static_cast<time_t>(config::kMinValidEpoch)) return;
  store_.saveClockEpoch(static_cast<uint32_t>(now));
}
