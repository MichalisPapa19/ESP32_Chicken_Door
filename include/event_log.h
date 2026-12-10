#pragma once
/**
 * @file event_log.h
 * @brief Τελευταίο συμβάν (εμφανίζεται στη σελίδα) + καταγραφή στη σειριακή.
 */

#include <Arduino.h>

class SystemClock;

class EventLog {
 public:
  explicit EventLog(const SystemClock& clock) : clock_(clock) {}

  void          add(const String& message);
  const String& last() const { return last_; }

 private:
  const SystemClock& clock_;
  String             last_;
};
