#pragma once
/**
 * @file event_log.h
 * @brief Τελευταίο συμβάν (εμφανίζεται στη σελίδα) + καταγραφή στη σειριακή.
 *
 * Τα συμβάντα αποθηκεύονται ως κωδικοί, όχι ως κείμενο: τη μετάφραση στη
 * γλώσσα του χρήστη την κάνει η σελίδα (web/index.html).
 */

#include <Arduino.h>

class SystemClock;

enum class Event : uint8_t {
  Boot,               ///< args: αιτία επανεκκίνησης, κατάσταση πόρτας
  Opening,
  Closing,
  Stopped,
  Closed,
  Opened,
  ClosedPositionSet,
  OpenPositionSet,    ///< args: ύψος σε mm
  DirectionFlipped,
  SettingsSaved,
  ClockSet,
};

/// Σταθερός κωδικός για το JSON API, π.χ. "open_position_set".
const char* eventCode(Event event);

struct LogEntry {
  String time;  ///< "ΗΗ/ΜΜ ΩΩ:ΛΛ", κενό αν δεν υπάρχει ώρα
  Event  event = Event::Boot;
  String arg1;
  String arg2;
};

class EventLog {
 public:
  explicit EventLog(const SystemClock& clock) : clock_(clock) {}

  void add(Event event, const String& arg1 = String(), const String& arg2 = String());

  bool            hasEntry() const { return hasEntry_; }
  const LogEntry& last() const { return last_; }

 private:
  const SystemClock& clock_;
  LogEntry           last_;
  bool               hasEntry_ = false;
};
