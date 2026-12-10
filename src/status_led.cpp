#include "status_led.h"

#include <Arduino.h>

#include "config.h"
#include "driver/gpio.h"

namespace status_led {

void begin() {
  gpio_reset_pin(static_cast<gpio_num_t>(config::kPinLed));
  pinMode(config::kPinLed, OUTPUT);
}

void update(bool moving, bool open) {
  const bool on = moving ? (millis() / config::kLedBlinkHalfPeriodMs) % 2 : open;
  digitalWrite(config::kPinLed, on ? HIGH : LOW);
}

}  // namespace status_led
