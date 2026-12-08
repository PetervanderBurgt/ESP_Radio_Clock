
#include "NTPServer.h"
#include <ESP8266WiFi.h>
#include <time.h>

#define MY_NTP_SERVER1 "ntppool.time.nl"
#define MY_NTP_SERVER2 "nl.pool.ntp.org"
#define MY_TZ "CET-1CEST,M3.5.0/02,M10.5.0/03"

constexpr uint32_t NTP_TIMEOUT_MS = 30000;
constexpr uint32_t NTP_POLL_INTERVAL_MS = 250;

// A timestamp sufficiently far in the past to identify an
// unsynchronised clock.
constexpr time_t VALID_TIME_THRESHOLD = 1700000000;

void NtpServer::setup() {
  if (WiFi.status() == WL_CONNECTED) {
    configTime(MY_TZ, MY_NTP_SERVER1, MY_NTP_SERVER2);
  }
}

bool NtpServer::is_time_valid() {
  return time(nullptr) >= VALID_TIME_THRESHOLD;
}

tm NtpServer::get_updated_time() {
  unsigned long start = millis();
  Serial.println("Waiting for NTP synchronisation...");

  while (!is_time_valid()) {
    if (millis() - start >= NTP_TIMEOUT_MS) {
      Serial.println("NTP synchronisation timed out.");
      ESP.restart();  // Power cycle ESP if no time is found.
    }
    delay(NTP_POLL_INTERVAL_MS);
  }

  Serial.println("NTP synchronisation successful.");
  return get_time();
}

tm NtpServer::get_time() {

  time_t currentTime = time(nullptr);

  tm time_var{};
  localtime_r(&currentTime, &time_var);

  return time_var;
}
