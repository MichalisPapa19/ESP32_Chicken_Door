#pragma once
/**
 * @file config.h
 * @brief Όλες οι σταθερές ρύθμισης του firmware σε ένα σημείο.
 *
 * Αλλαγές υλικού (pins, τύμπανο, μικροβήματα) ή δικτύου γίνονται μόνο εδώ.
 */

#include <cstdint>

// Ο πραγματικός κωδικός του WiFi μπαίνει στο include/secrets.h, που δεν ανεβαίνει
// στο git (βλ. include/secrets.example.h). Χωρίς αυτό ισχύει ο κωδικός "password".
#if __has_include("secrets.h")
#include "secrets.h"
#else
namespace secrets {
constexpr char kApPassword[] = "password";
}  // namespace secrets
#endif

namespace config {

// ----------------------------------------------------------------- Δίκτυο
constexpr char        kApSsid[]   = "Kotetsi";
constexpr const char* kApPassword = secrets::kApPassword;  // τουλάχιστον 8 χαρακτήρες
constexpr uint16_t    kHttpPort   = 80;
constexpr uint16_t kDnsPort      = 53;
constexpr uint32_t kSerialBaud   = 115200;

// ----------------------------------------------------------------- Ώρα
constexpr char     kTimezone[]          = "EET-2EEST,M3.5.0/3,M10.5.0/4";  // Ελλάδα
constexpr uint32_t kMinValidEpoch       = 1700000000UL;  // κάτω από αυτό η ώρα θεωρείται άκυρη
constexpr uint32_t kRestoreEpochOffsetS = 60;            // περίπου πόσο κράτησε η εκκίνηση

// ----------------------------------------------------------------- Pins
constexpr uint8_t kPinStep   = 25;
constexpr uint8_t kPinDir    = 26;
constexpr uint8_t kPinEnable = 27;  // A4988: LOW = ενεργό
constexpr uint8_t kPinLed    = 2;

// ----------------------------------------------------------------- Μηχανική
constexpr float kDrumDiameterMm = 19.5f;  // τύμπανο 18 mm + ντίζα 1.5 mm (κέντρο σύρματος)
constexpr float kFullStepsPerRev = 200.0f;
constexpr float kMicrosteps      = 8.0f;  // 1/8 βήμα (MS1 = MS2 = 3.3V)
constexpr float kPi              = 3.14159265f;
constexpr float kMmPerRev        = kPi * kDrumDiameterMm;                         // ≈ 61.3 mm
constexpr float kStepsPerMm      = kFullStepsPerRev * kMicrosteps / kMmPerRev;  // ≈ 42.4

constexpr float kJogSpeedMmS = 8.0f;    // ▲ / ▼ στη βαθμονόμηση
constexpr float kJogLimitMm  = 400.0f;  // ασφάλεια: το ▲ / ▼ σταματά μόνο του μετά από τόσα mm
constexpr float kAccelMmS2   = 40.0f;   // ομαλό ξεκίνημα / σταμάτημα

/// true: το μοτέρ κρατά την πόρτα ανοιχτή (αλλιώς πέφτει). false μόνο με αντίβαρο.
constexpr bool kHoldOpen = true;

// ----------------------------------------------------------------- Όρια ρυθμίσεων
constexpr float kTravelMinMm = 30.0f;
constexpr float kTravelMaxMm = 400.0f;
constexpr float kSpeedMinMmS = 3.0f;
constexpr float kSpeedMaxMmS = 30.0f;

// ----------------------------------------------------------------- Προεπιλογές
constexpr int   kDefaultOpenMinute  = 7 * 60;
constexpr int   kDefaultCloseMinute = 20 * 60;
constexpr float kDefaultTravelMm    = 250.0f;
constexpr float kDefaultSpeedMmS    = 12.0f;

// ----------------------------------------------------------------- Χρονισμοί
constexpr uint32_t kScheduleCheckIntervalMs = 5000;
constexpr uint32_t kClockSaveIntervalMs     = 10UL * 60UL * 1000UL;  // λιγότερες εγγραφές στη flash
constexpr uint32_t kLedBlinkHalfPeriodMs    = 125;
constexpr uint32_t kLoopIdleMs              = 2;

}  // namespace config
