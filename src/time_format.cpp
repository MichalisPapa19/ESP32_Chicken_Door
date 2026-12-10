#include "time_format.h"

namespace timefmt {

String formatHHMM(int minuteOfDay) {
  if (minuteOfDay < 0) return "--:--";
  const int hours = ((minuteOfDay / 60) % 24 + 24) % 24;
  char buf[6];
  snprintf(buf, sizeof buf, "%02d:%02d", hours, minuteOfDay % 60);
  return String(buf);
}

int parseHHMM(const String& text) {
  const int colon = text.indexOf(':');
  if (colon <= 0) return -1;
  const int hours   = text.substring(0, colon).toInt();
  const int minutes = text.substring(colon + 1).toInt();
  if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59) return -1;
  return hours * 60 + minutes;
}

}  // namespace timefmt
