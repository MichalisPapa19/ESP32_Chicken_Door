#pragma once
/**
 * @file door_controller.h
 * @brief Λογική της πόρτας: άνοιγμα, κλείσιμο, βαθμονόμηση, κατάσταση.
 *
 * Θέση 0 = κλειστή, θέση openSteps() = ανοιχτή. Όταν κλείνει το μοτέρ σβήνει
 * και η πόρτα κάθεται με το βάρος της, οπότε η μέτρηση ξεκινά σωστά από το 0.
 */

#include <cstdint>

class EventLog;
class SettingsStore;
struct Settings;

enum class DoorMotion : uint8_t { Idle, Opening, Closing, Jogging };

class DoorController {
 public:
  DoorController(Settings& settings, SettingsStore& store, EventLog& log)
      : settings_(settings), store_(store), log_(log) {}

  /// Επαναφέρει τη θέση μετά την εκκίνηση.
  void begin();

  /// Καλείται σε κάθε loop(): ολοκληρώνει μια κίνηση που τελείωσε.
  void update();

  // Εντολές. Όσο κινείται, δεκτό είναι μόνο το stop().
  void open();
  void close();
  void jog(int direction);  ///< > 0 πάνω, < 0 κάτω
  void stop();

  // Βαθμονόμηση. Επιστρέφουν false αν η εντολή δεν εφαρμόστηκε.
  bool markClosedHere();
  bool markOpenHere();
  bool toggleDirection();

  bool        isMotorRunning() const;
  bool        isMoving() const { return motion_ != DoorMotion::Idle; }
  bool        isOpen() const;
  float       positionMm() const;
  /// "closed", "open", "opening", "closing", "moving" ή "stopped" (ενδιάμεσα).
  const char* stateCode() const;

 private:
  int32_t openSteps() const;
  void    startMove(int32_t target, float speedMmS, DoorMotion kind);

  Settings&      settings_;
  SettingsStore& store_;
  EventLog&      log_;
  DoorMotion     motion_ = DoorMotion::Idle;
};
