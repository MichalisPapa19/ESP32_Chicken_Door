#include "web_interface.h"

#include <WiFi.h>

#include "config.h"
#include "door_controller.h"
#include "door_scheduler.h"
#include "event_log.h"
#include "settings.h"
#include "system_clock.h"
#include "time_format.h"

// web/index.html, ενσωματωμένο από το PlatformIO (board_build.embed_txtfiles).
extern const char kIndexHtmlStart[] asm("_binary_web_index_html_start");
extern const char kIndexHtmlEnd[] asm("_binary_web_index_html_end");

namespace {

constexpr char kMimeHtml[] = "text/html; charset=utf-8";
constexpr char kMimeJson[] = "application/json; charset=utf-8";
constexpr char kMimeText[] = "text/plain";

/// Ασφαλής τιμή για συμβολοσειρά JSON.
String jsonEscape(const String& in) {
  String out;
  out.reserve(in.length() + 8);
  for (size_t i = 0; i < in.length(); ++i) {
    const char c = in[i];
    switch (c) {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) >= 0x20) out += c;
        break;
    }
  }
  return out;
}

String jsonString(const String& value) { return "\"" + jsonEscape(value) + "\""; }

/// Κενό κείμενο -> null.
String jsonStringOrNull(const String& value) {
  return value.length() ? jsonString(value) : String("null");
}

/// {"time":..,"code":..,"args":[..]} ή null.
String eventJson(const EventLog& log) {
  if (!log.hasEntry()) return "null";
  const LogEntry& e = log.last();
  String json = "{\"time\":" + jsonStringOrNull(e.time);
  json += ",\"code\":" + jsonString(eventCode(e.event));
  json += ",\"args\":[";
  if (e.arg1.length()) json += jsonString(e.arg1);
  if (e.arg2.length()) json += "," + jsonString(e.arg2);
  json += "]}";
  return json;
}

bool inRange(float v, float lo, float hi) { return v >= lo && v <= hi; }

}  // namespace

WebInterface::WebInterface(DoorController& door, DoorScheduler& scheduler, Settings& settings,
                           SettingsStore& store, SystemClock& clock, EventLog& log)
    : server_(config::kHttpPort),
      door_(door),
      scheduler_(scheduler),
      settings_(settings),
      store_(store),
      clock_(clock),
      log_(log) {}

void WebInterface::begin() {
  server_.on("/", HTTP_GET, [this] { handleIndex(); });
  server_.on("/api/status", HTTP_GET, [this] { handleStatus(); });

  server_.on("/api/open", HTTP_POST, [this] { door_.open();  sendOk(); });
  server_.on("/api/close", HTTP_POST, [this] { door_.close(); sendOk(); });
  server_.on("/api/stop", HTTP_POST, [this] { door_.stop();  sendOk(); });
  server_.on("/api/jog", HTTP_POST, [this] {
    door_.jog(server_.arg("dir").toInt() > 0 ? 1 : -1);
    sendOk();
  });

  server_.on("/api/setclosed", HTTP_POST, [this] { door_.markClosedHere();  sendOk(); });
  server_.on("/api/setopen", HTTP_POST, [this] { door_.markOpenHere();    sendOk(); });
  server_.on("/api/flipdir", HTTP_POST, [this] { door_.toggleDirection(); sendOk(); });

  server_.on("/api/settings", HTTP_POST, [this] { handleSettings(); });
  server_.on("/api/settime", HTTP_POST, [this] { handleSetTime(); });

  server_.onNotFound([this] { handleNotFound(); });
  server_.begin();
}

void WebInterface::update() { server_.handleClient(); }

void WebInterface::handleIndex() {
  const size_t length = kIndexHtmlEnd - kIndexHtmlStart - 1;  // χωρίς το τελικό '\0'
  server_.send_P(200, kMimeHtml, kIndexHtmlStart, length);
}

void WebInterface::handleStatus() {
  String json;
  json.reserve(320);
  json += "{\"state\":";
  json += jsonString(door_.stateCode());
  json += ",\"pos\":";
  json += String(door_.positionMm(), 0);
  json += ",\"time\":";
  json += jsonStringOrNull(clock_.nowText());
  json += ",\"approx\":";
  json += clock_.isApproximate() ? "true" : "false";
  json += ",\"event\":";
  json += eventJson(log_);
  json += ",\"cfg\":{\"open\":";
  json += jsonString(timefmt::formatHHMM(settings_.openMinute));
  json += ",\"close\":";
  json += jsonString(timefmt::formatHHMM(settings_.closeMinute));
  json += ",\"travel\":";
  json += String(settings_.travelMm, 0);
  json += ",\"speed\":";
  json += String(settings_.speedMmS, 0);
  json += "}}";
  server_.send(200, kMimeJson, json);
}

void WebInterface::handleSettings() {
  if (server_.hasArg("open")) {
    const int m = timefmt::parseHHMM(server_.arg("open"));
    if (m >= 0) settings_.openMinute = m;
  }
  if (server_.hasArg("close")) {
    const int m = timefmt::parseHHMM(server_.arg("close"));
    if (m >= 0) settings_.closeMinute = m;
  }
  if (server_.hasArg("travel")) {
    const float v = server_.arg("travel").toFloat();
    if (inRange(v, config::kTravelMinMm, config::kTravelMaxMm)) settings_.travelMm = v;
  }
  if (server_.hasArg("speed")) {
    const float v = server_.arg("speed").toFloat();
    if (inRange(v, config::kSpeedMinMmS, config::kSpeedMaxMmS)) settings_.speedMmS = v;
  }

  store_.save(settings_);
  scheduler_.reevaluate();  // ο χρήστης άλλαξε κάτι: εφάρμοσε το ωράριο τώρα
  log_.add(Event::SettingsSaved);
  sendOk();
}

void WebInterface::handleSetTime() {
  const uint32_t epoch = strtoul(server_.arg("epoch").c_str(), nullptr, 10);
  if (clock_.setFromEpoch(epoch, !door_.isMotorRunning())) {
    scheduler_.reevaluate();
    log_.add(Event::ClockSet);
  }
  sendOk();
}

void WebInterface::handleNotFound() {
  // Κάθε άλλη διεύθυνση -> στη σελίδα της πόρτας (captive portal).
  server_.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
  server_.send(302, kMimeText, "");
}

void WebInterface::sendOk() { server_.send(200, kMimeText, "ok"); }
