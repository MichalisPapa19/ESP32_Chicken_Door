#include "door_controller.h"

#include <Arduino.h>

#include <cmath>

#include "config.h"
#include "event_log.h"
#include "settings.h"
#include "stepper.h"

void DoorController::begin() {
  // Χωρίς ρεύμα το μοτέρ δεν κρατά, άρα η πόρτα έχει πέσει κάτω (κλειστή).
  // Με αντίβαρο (kHoldOpen = false) η πόρτα έμεινε όπου ήταν.
  const int32_t saved = store_.loadPosition();
  stepper::setPosition(config::kHoldOpen ? 0 : saved);
}

void DoorController::update() {
  if (motion_ == DoorMotion::Idle || stepper::isRunning()) return;
  motion_ = DoorMotion::Idle;

  const int32_t pos = stepper::position();
  if (pos == 0 || !config::kHoldOpen) stepper::disable();  // κλειστή: κάθεται με το βάρος της
  store_.savePosition(pos);

  if (pos == 0) {
    log_.add(Event::Closed);
  } else if (pos == openSteps()) {
    log_.add(Event::Opened);
  }
}

void DoorController::open() {
  if (stepper::isRunning() || stepper::position() == openSteps()) return;
  log_.add(Event::Opening);
  startMove(openSteps(), settings_.speedMmS, DoorMotion::Opening);
}

void DoorController::close() {
  if (stepper::isRunning() || stepper::position() == 0) return;
  log_.add(Event::Closing);
  startMove(0, settings_.speedMmS, DoorMotion::Closing);
}

void DoorController::jog(int direction) {
  const int     sign   = direction > 0 ? 1 : -1;
  const int32_t offset = static_cast<int32_t>(sign * config::kJogLimitMm * config::kStepsPerMm);
  startMove(stepper::position() + offset, config::kJogSpeedMmS, DoorMotion::Jogging);
}

void DoorController::stop() {
  if (!stepper::isRunning()) return;
  stepper::stop();
  log_.add(Event::Stopped);
}

bool DoorController::markClosedHere() {
  if (stepper::isRunning()) return false;
  stepper::setPosition(0);
  stepper::disable();
  store_.savePosition(0);
  log_.add(Event::ClosedPositionSet);
  return true;
}

bool DoorController::markOpenHere() {
  if (stepper::isRunning()) return false;
  const float mm = positionMm();
  if (mm <= config::kTravelMinMm) return false;
  settings_.travelMm = mm;
  store_.save(settings_);
  log_.add(Event::OpenPositionSet, String(mm, 0));
  return true;
}

bool DoorController::toggleDirection() {
  if (stepper::isRunning()) return false;
  settings_.invertDirection = !settings_.invertDirection;
  store_.save(settings_);
  log_.add(Event::DirectionFlipped);
  return true;
}

bool DoorController::isMotorRunning() const { return stepper::isRunning(); }

bool DoorController::isOpen() const {
  const int32_t pos = stepper::position();
  return pos != 0 && pos == openSteps();
}

float DoorController::positionMm() const { return stepper::position() / config::kStepsPerMm; }

const char* DoorController::stateCode() const {
  switch (motion_) {
    case DoorMotion::Opening: return "opening";
    case DoorMotion::Closing: return "closing";
    case DoorMotion::Jogging: return "moving";
    case DoorMotion::Idle:    break;
  }
  const int32_t pos = stepper::position();
  if (pos == 0) return "closed";
  if (pos == openSteps()) return "open";
  return "stopped";
}

int32_t DoorController::openSteps() const {
  return static_cast<int32_t>(lroundf(settings_.travelMm * config::kStepsPerMm));
}

void DoorController::startMove(int32_t target, float speedMmS, DoorMotion kind) {
  if (stepper::isRunning()) return;  // όσο κινείται, μόνο το Στοπ
  motion_ = kind;
  stepper::moveTo(target, speedMmS * config::kStepsPerMm, config::kAccelMmS2 * config::kStepsPerMm,
                  settings_.invertDirection);
}
