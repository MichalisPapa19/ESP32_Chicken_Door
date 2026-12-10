#pragma once
/**
 * @file captive_portal.h
 * @brief Δικό του WiFi (access point) + DNS που στέλνει κάθε διεύθυνση στο ESP32,
 *        ώστε η σελίδα να ανοίγει μόνη της στο κινητό.
 */

#include <DNSServer.h>

class CaptivePortal {
 public:
  void begin();
  void update();

 private:
  DNSServer dns_;
};
