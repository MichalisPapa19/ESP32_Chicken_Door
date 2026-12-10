#pragma once
/**
 * @file stepper.h
 * @brief Οδήγηση του A4988 με γεννήτρια βημάτων σε hardware timer.
 *
 * Τα βήματα βγαίνουν από interrupt, οπότε η κίνηση είναι ομαλή και το stop()
 * δουλεύει πάντα, όσο απασχολημένο κι αν είναι το loop (WiFi, web server).
 * Το module δουλεύει μόνο σε βήματα· τη μετατροπή σε mm την κάνει ο καλών.
 */

#include <cstdint>

namespace stepper {

/// Ρυθμίζει τα pins και ξεκινά τον timer. Καλείται μία φορά στο setup().
void begin();

/// Ξαναδηλώνει τα pins ως εξόδους (π.χ. μετά την εκκίνηση του WiFi). Αφήνει το μοτέρ σβηστό.
void initPins();

/// Ρεύμα στο μοτέρ (κρατά τη θέση του).
void enable();

/// Σβήνει το μοτέρ, εκτός αν κινείται.
void disable();

/**
 * Ξεκινά κίνηση προς την απόλυτη θέση @p target με τραπεζοειδή ράμπα.
 * @param maxStepsPerSec   ταχύτητα πλεύσης
 * @param accelStepsPerSec2 επιτάχυνση / επιβράδυνση
 * @param invertDirection  αντιστροφή του σήματος DIR
 */
void moveTo(int32_t target, float maxStepsPerSec, float accelStepsPerSec2, bool invertDirection);

/// Άμεσο σταμάτημα· η τρέχουσα θέση γίνεται στόχος.
void stop();

int32_t position();
void    setPosition(int32_t steps);
bool    isRunning();

}  // namespace stepper
