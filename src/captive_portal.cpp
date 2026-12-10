#include "captive_portal.h"

#include <WiFi.h>

#include "config.h"

void CaptivePortal::begin() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(config::kApSsid, config::kApPassword);
  dns_.start(config::kDnsPort, "*", WiFi.softAPIP());
}

void CaptivePortal::update() { dns_.processNextRequest(); }
