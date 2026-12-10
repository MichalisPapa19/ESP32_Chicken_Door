#pragma once
/**
 * @file settings.h
 * @brief Ρυθμίσεις χρήστη και μόνιμη αποθήκευσή τους στη flash (NVS).
 *
 * Τα ονόματα namespace / κλειδιών είναι ίδια με την πρώτη έκδοση,
 * ώστε μια αναβάθμιση firmware να κρατά τις αποθηκευμένες ρυθμίσεις.
 */

#include <Preferences.h>

#include <cstdint>

#include "config.h"

/// Ρυθμίσεις που αλλάζει ο χρήστης από τη σελίδα.
struct Settings {
  int   openMinute      = config::kDefaultOpenMinute;   ///< λεπτά από τα μεσάνυχτα
  int   closeMinute     = config::kDefaultCloseMinute;  ///< λεπτά από τα μεσάνυχτα
  float travelMm        = config::kDefaultTravelMm;     ///< ύψος ανοίγματος
  float speedMmS        = config::kDefaultSpeedMmS;     ///< ταχύτητα ανοίγματος / κλεισίματος
  bool  invertDirection = false;  ///< αλλαγή φοράς (ανάλογα με το πώς τυλίγεται το σύρμα)
};

/// Η μόνη κλάση που διαβάζει / γράφει στη flash.
class SettingsStore {
 public:
  Settings load();
  void     save(const Settings& settings);

  int32_t loadPosition();
  void    savePosition(int32_t steps);

  uint32_t loadClockEpoch();
  void     saveClockEpoch(uint32_t epoch);

 private:
  Preferences prefs_;
};
