#include "stepper.h"

#include <Arduino.h>

#include "config.h"
#include "driver/gpio.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"

namespace stepper {
namespace {

// Κάθε kTickUs ο timer προσθέτει την ταχύτητα σε έναν συσσωρευτή φάσης· όταν
// ξεχειλίσει βγάζει βήμα. Κάθε 1 ms αλλάζει η ταχύτητα (ράμπα).
// Στο interrupt μόνο ακέραιοι. Ταχύτητες σε χιλιοστά-βήματος / s.
constexpr uint32_t kTickUs      = 40;
constexpr int32_t  kTickHz      = 1000000 / kTickUs;
constexpr int32_t  kTicksPerMs  = 1000 / kTickUs;
constexpr int32_t  kPhaseFull   = kTickHz * 1000;
constexpr int32_t  kStartSpeed  = 80 * 1000;  // ξεκινά / σταματά στα 80 βήματα/s
constexpr uint32_t kStepMask    = 1UL << config::kPinStep;
constexpr uint32_t kDirSetupUs  = 20;  // DIR πριν το πρώτο βήμα
constexpr uint32_t kEnableSettleMs = 5;

hw_timer_t*  tickTimer = nullptr;
portMUX_TYPE mux       = portMUX_INITIALIZER_UNLOCKED;

// Κοινή κατάσταση με το interrupt (πάντα μέσα σε mux).
volatile int32_t pos       = 0;
volatile int32_t target    = 0;
volatile int32_t dir       = 1;
volatile int32_t speed     = 0;
volatile int32_t maxSpeed  = 0;
volatile int32_t accel     = 1;
volatile int32_t phase     = 0;
volatile int32_t msCounter = 0;
volatile bool    running   = false;
volatile bool    stepHigh  = false;

void IRAM_ATTR onTick() {
  portENTER_CRITICAL_ISR(&mux);

  if (stepHigh) {  // τέλος παλμού
    REG_WRITE(GPIO_OUT_W1TC_REG, kStepMask);
    stepHigh = false;
  }

  if (running) {
    if (++msCounter >= kTicksPerMs) {  // κάθε 1 ms: ράμπα ταχύτητας
      msCounter = 0;
      const int32_t remaining = (target - pos) * dir;
      const int32_t v         = speed / 1000;
      if (remaining <= v * v / (2 * accel) + 1) {
        const int32_t n = speed - accel;
        speed = n < kStartSpeed ? kStartSpeed : n;
      } else if (speed < maxSpeed) {
        const int32_t n = speed + accel;
        speed = n > maxSpeed ? maxSpeed : n;
      }
    }

    phase += speed;
    if (phase >= kPhaseFull) {
      phase -= kPhaseFull;
      REG_WRITE(GPIO_OUT_W1TS_REG, kStepMask);  // αρχή παλμού
      stepHigh = true;
      pos += dir;
      if (pos == target) {
        running = false;
        speed   = 0;
        phase   = 0;
      }
    }
  }

  portEXIT_CRITICAL_ISR(&mux);
}

void startTimer() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  tickTimer = timerBegin(1000000);  // 1 MHz
  timerAttachInterrupt(tickTimer, &onTick);
  timerAlarm(tickTimer, kTickUs, true, 0);
#else
  tickTimer = timerBegin(0, 80, true);  // 80 MHz / 80 = 1 MHz
  timerAttachInterrupt(tickTimer, &onTick, true);
  timerAlarmWrite(tickTimer, kTickUs, true);
  timerAlarmEnable(tickTimer);
#endif
}

}  // namespace

void begin() {
  initPins();
  startTimer();
}

void initPins() {
  const uint8_t pins[] = {config::kPinStep, config::kPinDir, config::kPinEnable};
  for (uint8_t p : pins) {
    gpio_reset_pin(static_cast<gpio_num_t>(p));
    pinMode(p, OUTPUT);
  }
  digitalWrite(config::kPinStep, LOW);
  digitalWrite(config::kPinDir, LOW);
  digitalWrite(config::kPinEnable, HIGH);  // σβηστό
}

void enable() {
  digitalWrite(config::kPinEnable, LOW);
  delay(kEnableSettleMs);
}

void disable() {
  if (!running) digitalWrite(config::kPinEnable, HIGH);
}

void moveTo(int32_t targetSteps, float maxStepsPerSec, float accelStepsPerSec2, bool invertDirection) {
  const int32_t from = position();
  if (targetSteps == from) return;

  const int32_t direction = targetSteps > from ? 1 : -1;
  enable();
  digitalWrite(config::kPinDir, ((direction > 0) != invertDirection) ? HIGH : LOW);
  delayMicroseconds(kDirSetupUs);

  const int32_t vmax = static_cast<int32_t>(maxStepsPerSec * 1000.0f);
  const int32_t acc  = static_cast<int32_t>(accelStepsPerSec2);

  portENTER_CRITICAL(&mux);
  target    = targetSteps;
  dir       = direction;
  maxSpeed  = vmax < kStartSpeed ? kStartSpeed : vmax;
  accel     = acc < 1 ? 1 : acc;
  speed     = kStartSpeed;
  phase     = 0;
  msCounter = 0;
  running   = true;
  portEXIT_CRITICAL(&mux);
}

void stop() {
  portENTER_CRITICAL(&mux);
  running = false;
  speed   = 0;
  phase   = 0;
  target  = pos;
  portEXIT_CRITICAL(&mux);
}

int32_t position() {
  portENTER_CRITICAL(&mux);
  const int32_t p = pos;
  portEXIT_CRITICAL(&mux);
  return p;
}

void setPosition(int32_t steps) {
  portENTER_CRITICAL(&mux);
  pos = target = steps;
  running = false;
  speed   = 0;
  portEXIT_CRITICAL(&mux);
}

bool isRunning() { return running; }

}  // namespace stepper
