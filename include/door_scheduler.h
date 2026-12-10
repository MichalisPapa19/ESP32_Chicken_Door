#pragma once
/**
 * @file door_scheduler.h
 * @brief Αυτόματο άνοιγμα / κλείσιμο με βάση το ωράριο.
 *
 * Ενεργεί μόνο όταν αλλάζει το τι «θέλει» το ωράριο, οπότε μια χειροκίνητη
 * εντολή ισχύει μέχρι την επόμενη αλλαγή. Μετά από εκκίνηση (π.χ. διακοπή
 * ρεύματος) η πόρτα δεν κινείται μόνη της: περιμένει την επόμενη αλλαγή.
 */

#include <cstdint>

class DoorController;
class SystemClock;
struct Settings;

class DoorScheduler {
 public:
  DoorScheduler(const Settings& settings, const SystemClock& clock, DoorController& door)
      : settings_(settings), clock_(clock), door_(door) {}

  /// Καλείται σε κάθε loop()· ελέγχει το ωράριο ανά kScheduleCheckIntervalMs.
  void update();

  /// Εφαρμόζει το ωράριο στον επόμενο έλεγχο (μετά από αλλαγή ρυθμίσεων ή ώρας).
  void reevaluate();

  /// true αν η πόρτα πρέπει να είναι ανοιχτή τη στιγμή @p now.
  /// Δουλεύει και όταν το κλείσιμο είναι μετά τα μεσάνυχτα.
  static bool isOpenPeriod(int now, int openMinute, int closeMinute);

 private:
  enum class Target : int8_t { Unknown = -1, Closed = 0, Open = 1 };

  const Settings&    settings_;
  const SystemClock& clock_;
  DoorController&    door_;
  Target             lastTarget_  = Target::Unknown;
  bool               skipNext_    = true;  // μετά την εκκίνηση: μόνο καταγραφή, όχι κίνηση
  uint32_t           lastCheckMs_ = 0;
};
