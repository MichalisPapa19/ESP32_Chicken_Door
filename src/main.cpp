/**
 * @file main.cpp
 * @brief Αυτόματη πόρτα κοτετσιού - ESP32 + A4988 + NEMA17 (42BYGHW208)
 *        + τύμπανο (καρούλι) με ντίζα / συρματόσχοινο.
 *
 * Εδώ γίνεται μόνο η σύνδεση των modules και ο κύκλος loop().
 * Λειτουργία και βαθμονόμηση: βλ. README.md.
 */

#include <Arduino.h>

#include "captive_portal.h"
#include "config.h"
#include "door_controller.h"
#include "door_scheduler.h"
#include "esp_system.h"
#include "event_log.h"
#include "settings.h"
#include "status_led.h"
#include "stepper.h"
#include "system_clock.h"
#include "web_interface.h"

namespace {

SettingsStore  store;
Settings       settings;
SystemClock    systemClock(store);
EventLog       eventLog(systemClock);
DoorController door(settings, store, eventLog);
DoorScheduler  scheduler(settings, systemClock, door);
CaptivePortal  portal;
WebInterface   web(door, scheduler, settings, store, systemClock, eventLog);

/// Κωδικός αιτίας επανεκκίνησης· τη μετάφραση την κάνει η σελίδα.
const char* resetReasonCode(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON:  return "power_on";
    case ESP_RST_EXT:      return "reset_button";
    case ESP_RST_SW:       return "software";
    case ESP_RST_PANIC:    return "panic";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "watchdog";
    case ESP_RST_BROWNOUT: return "brownout";
    default:               return "unknown";
  }
}

}  // namespace

void setup() {
  Serial.begin(config::kSerialBaud);

  stepper::begin();
  status_led::begin();

  settings = store.load();
  door.begin();
  systemClock.begin();

  portal.begin();
  // Για σιγουριά: ξαναδηλώνουμε τα pins μετά την εκκίνηση του WiFi.
  stepper::initPins();
  status_led::begin();

  web.begin();

  eventLog.add(Event::Boot, resetReasonCode(esp_reset_reason()), door.stateCode());
}

void loop() {
  portal.update();
  web.update();
  door.update();
  scheduler.update();
  systemClock.update(!door.isMotorRunning());
  status_led::update(door.isMoving(), door.isOpen());
  delay(config::kLoopIdleMs);
}
