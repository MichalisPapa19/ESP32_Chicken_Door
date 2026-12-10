#include "event_log.h"

#include "system_clock.h"

void EventLog::add(const String& message) {
  last_ = clock_.nowText() + " - " + message;
  Serial.println(last_);
}
