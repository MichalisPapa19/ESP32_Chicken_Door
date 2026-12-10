#include "door_scheduler.h"

#include <Arduino.h>

#include "config.h"
#include "door_controller.h"
#include "settings.h"
#include "system_clock.h"

bool DoorScheduler::isOpenPeriod(int now, int openMinute, int closeMinute) {
  if (openMinute <= closeMinute) return now >= openMinute && now < closeMinute;
  return now >= openMinute || now < closeMinute;
}

void DoorScheduler::reevaluate() {
  lastTarget_ = Target::Unknown;
  skipNext_   = false;
}

void DoorScheduler::update() {
  if (millis() - lastCheckMs_ < config::kScheduleCheckIntervalMs) return;
  lastCheckMs_ = millis();

  if (door_.isMotorRunning()) return;

  int now;
  if (!clock_.minuteOfDay(now)) return;

  const Target target = isOpenPeriod(now, settings_.openMinute, settings_.closeMinute)
                            ? Target::Open
                            : Target::Closed;
  if (target == lastTarget_) return;
  lastTarget_ = target;

  if (skipNext_) {
    skipNext_ = false;
    return;
  }

  if (target == Target::Open) {
    door_.open();
  } else {
    door_.close();
  }
}
