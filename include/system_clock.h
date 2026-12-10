#pragma once
/**
 * @file system_clock.h
 * @brief Ώρα συστήματος χωρίς internet / RTC.
 *
 * Η ώρα ρυθμίζεται από το κινητό και αποθηκεύεται περιοδικά στη flash.
 * Μετά από διακοπή ρεύματος επανέρχεται η τελευταία αποθηκευμένη ώρα και
 * σημειώνεται ως «κατά προσέγγιση» μέχρι να ρυθμιστεί ξανά.
 */

#include <Arduino.h>

#include <cstdint>

class SettingsStore;

class SystemClock {
 public:
  explicit SystemClock(SettingsStore& store) : store_(store) {}

  /// Ορίζει ζώνη ώρας και επαναφέρει την τελευταία αποθηκευμένη ώρα.
  void begin();

  /**
   * Αποθηκεύει περιοδικά την ώρα στη flash.
   * @param flashWriteAllowed false όσο κινείται το μοτέρ (η εγγραφή στη flash
   *                          καθυστερεί τα interrupts και «σκαλώνει» τα βήματα).
   */
  void update(bool flashWriteAllowed);

  /// Ρύθμιση από epoch (δευτερόλεπτα UTC). Επιστρέφει false αν η τιμή είναι άκυρη.
  bool setFromEpoch(uint32_t epoch, bool flashWriteAllowed);

  /// Τρέχουσα τοπική ώρα σε λεπτά από τα μεσάνυχτα. false αν δεν υπάρχει ώρα.
  bool minuteOfDay(int& out) const;

  /// "ΗΗ/ΜΜ ΩΩ:ΛΛ", ή κενό αν δεν υπάρχει ώρα.
  String nowText() const;

  bool isApproximate() const { return approximate_; }

 private:
  void persist(bool force, bool flashWriteAllowed);

  SettingsStore& store_;
  bool           approximate_ = false;
  uint32_t       lastSaveMs_  = 0;
};
