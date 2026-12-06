#include "WifiManagerWrapper.h"
#include "NTPServer.h"
#include "TM1637Wrapper.h"
#include <time.h>
#include "LedStrip.h"
#include "RotaryEncoder.h"
#include "DfplayerMiniWrapper.h"
#include "GlobalVariables.h"


WifiManagerWrapper WifiWrapper;
NtpServer timeServer;
TM1637Wrapper ClockDisplay;
LedStrip AlarmLeds;
RotaryEncoder Encoder;
DfPlayerMiniWrapper Dfplayer;

tm current_time;  // Structure to hold the current time.

CustomTime alarm_times[7] = { 0, 0, 0 };  // Formatted in HHmmss

extern bool alarm_on[7];

bool snoozeRequested = false;


// the setup function runs once when you press reset or power the board
void setup() {
  // initialize digital pin LED_BUILTIN as an output.
  Serial.begin(115200);
  Serial.println("Beginning Clock");
  Dfplayer.setup();
  WifiWrapper.setup();
  timeServer.setup();
  Encoder.setup();
  ClockDisplay.setup();
  AlarmLeds.setup();

  pinMode(LED_BUILTIN, OUTPUT);

  current_time = timeServer.get_updated_time();
  ClockDisplay.set_time(current_time.tm_hour, current_time.tm_min, current_time.tm_sec);
}

// the loop function runs over and over again forever
void loop() {

  // Check whether NTP has provided a valid time if not do the loop and exit.
  if (!timeServer.is_time_valid()) {
    ClockDisplay.loop(current_time);
    AlarmLeds.loop(current_time);
    Encoder.rotary_loop();
    Dfplayer.loop();
    return;
  }

  time_t now = time(nullptr);
  localtime_r(&now, &current_time);
  // Serial.println(current_time.tm_hour * 10000 + current_time.tm_min * 100 + current_time.tm_sec * 1);

  uint8_t weekday = current_time.tm_wday;  // 0 = Sunday ... 6 = Saturday
  uint8_t weekday_monday_first = (weekday + 6) % 7;

  if (alarm_on[weekday_monday_first] && current_time.tm_hour == alarm_times[weekday_monday_first].hours && current_time.tm_min == alarm_times[weekday_monday_first].minutes && current_time.tm_sec == alarm_times[weekday_monday_first].seconds) {
    //Turn Alarm on
    Serial.println("Alarm should go off here");
    Dfplayer.playRandomAlarm();
  }

  if (snoozeRequested) {
    //Turn Alarm off
    Serial.println("Alarm should be turned off");
    Dfplayer.stopAlarm();
    snoozeRequested = false;
  }

  ClockDisplay.loop(current_time);
  AlarmLeds.loop(current_time);
  Encoder.rotary_loop();
  Dfplayer.loop();
}