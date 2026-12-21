#pragma once

#include <cstdio>
#include <string>

#include "esp_event.h"
#include "esp_wifi.h"
#include "esphome/core/defines.h"

#ifdef USE_ESP32_CRASH_HANDLER
#include "esphome/components/esp32/crash_handler.h"
#endif

inline std::string &last_failure_text() {
  static std::string value = "none";
  return value;
}

inline bool &last_failure_wifi_outage() {
  static bool outage = false;
  return outage;
}

inline const char *last_failure_wifi_reason(uint8_t reason) {
  switch (reason) {
    case WIFI_REASON_AUTH_EXPIRE:
      return "Auth Expired";
    case WIFI_REASON_ASSOC_EXPIRE:
      return "Association Expired";
    case WIFI_REASON_BEACON_TIMEOUT:
      return "Beacon Timeout";
    case WIFI_REASON_NO_AP_FOUND:
      return "Probe Request Unsuccessful";
    case WIFI_REASON_AUTH_FAIL:
      return "Authentication Failed";
    case WIFI_REASON_ASSOC_FAIL:
      return "Association Failed";
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
      return "Handshake Failed";
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
      return "4-Way Handshake Timeout";
    case WIFI_REASON_CONNECTION_FAIL:
      return "Connection Failed";
    case WIFI_REASON_ROAMING:
      return "Station Roaming";
    default:
      return "Unspecified";
  }
}

inline void last_failure_wifi_handler(void *, esp_event_base_t base, int32_t id, void *data) {
  if (base != WIFI_EVENT || id != WIFI_EVENT_STA_DISCONNECTED || data == nullptr) {
    return;
  }
  const auto *event = static_cast<wifi_event_sta_disconnected_t *>(data);
  if (event->reason == WIFI_REASON_ROAMING) {
    return;
  }
  // Keep the first drop of an outage. Later reconnect attempts would overwrite it.
  if (last_failure_wifi_outage()) {
    return;
  }
  last_failure_wifi_outage() = true;
  char buf[96];
  snprintf(buf, sizeof(buf), "wifi: %s rssi=%d", last_failure_wifi_reason(event->reason),
           static_cast<int>(event->rssi));
  last_failure_text() = buf;
}

inline void last_failure_on_connect() { last_failure_wifi_outage() = false; }

inline void last_failure_setup() {
  esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &last_failure_wifi_handler, nullptr);
#ifdef USE_ESP32_CRASH_HANDLER
  if (esphome::esp32::crash_handler_has_data()) {
    last_failure_text() = "crash: previous boot";
  }
#endif
}
