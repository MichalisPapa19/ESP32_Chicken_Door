#include "event_log.h"

#include "system_clock.h"

const char* eventCode(Event event) {
  switch (event) {
    case Event::Boot:              return "boot";
    case Event::Opening:           return "opening";
    case Event::Closing:           return "closing";
    case Event::Stopped:           return "stopped";
    case Event::Closed:            return "closed";
    case Event::Opened:            return "opened";
    case Event::ClosedPositionSet: return "closed_position_set";
    case Event::OpenPositionSet:   return "open_position_set";
    case Event::DirectionFlipped:  return "direction_flipped";
    case Event::SettingsSaved:     return "settings_saved";
    case Event::ClockSet:          return "clock_set";
  }
  return "unknown";
}

void EventLog::add(Event event, const String& arg1, const String& arg2) {
  last_.time  = clock_.nowText();
  last_.event = event;
  last_.arg1  = arg1;
  last_.arg2  = arg2;
  hasEntry_   = true;

  // Σειριακή: "10/12 07:00 opened" ή "-- boot (power_on, closed)"
  String line = last_.time.length() ? last_.time : String("--");
  line += ' ';
  line += eventCode(event);
  if (arg1.length()) {
    line += " (" + arg1;
    if (arg2.length()) line += ", " + arg2;
    line += ')';
  }
  Serial.println(line);
}
