#pragma once
/**
 * @file time_format.h
 * @brief Μετατροπές ώρας "ΩΩ:ΛΛ" <-> λεπτά από τα μεσάνυχτα.
 */

#include <Arduino.h>

namespace timefmt {

constexpr int kMinutesPerDay = 24 * 60;

/// Λεπτά -> "ΩΩ:ΛΛ". Αρνητική τιμή -> "--:--".
String formatHHMM(int minuteOfDay);

/// "ΩΩ:ΛΛ" -> λεπτά από τα μεσάνυχτα, ή -1 αν η τιμή δεν είναι έγκυρη.
int parseHHMM(const String& text);

}  // namespace timefmt
