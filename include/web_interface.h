#pragma once
/**
 * @file web_interface.h
 * @brief HTTP server: η σελίδα ελέγχου και το JSON API που χρησιμοποιεί.
 *
 *   GET  /               σελίδα (web/index.html)
 *   GET  /api/status     κατάσταση σε JSON
 *   POST /api/open | close | stop | jog(dir) | setclosed | setopen | flipdir
 *   POST /api/settings   open, close (ΩΩ:ΛΛ), travel (mm), speed (mm/s)
 *   POST /api/settime    epoch (δευτερόλεπτα UTC)
 */

#include <WebServer.h>

class DoorController;
class DoorScheduler;
class EventLog;
class SettingsStore;
class SystemClock;
struct Settings;

class WebInterface {
 public:
  WebInterface(DoorController& door, DoorScheduler& scheduler, Settings& settings,
               SettingsStore& store, SystemClock& clock, EventLog& log);

  void begin();
  void update();

 private:
  void handleIndex();
  void handleStatus();
  void handleSettings();
  void handleSetTime();
  void handleNotFound();
  void sendOk();

  WebServer      server_;
  DoorController& door_;
  DoorScheduler&  scheduler_;
  Settings&       settings_;
  SettingsStore&  store_;
  SystemClock&    clock_;
  EventLog&       log_;
};
