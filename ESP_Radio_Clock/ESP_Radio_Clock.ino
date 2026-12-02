#include "WifiManagerWrapper.h"
#include "NTPServer.h"
#include "TM1637Wrapper.h"
#include <time.h>
#include "CSE_MillisTimer.h"
#include "LedStrip.h"
#include "RotaryEncoder.h"
#include "DfplayerMiniWrapper.h"
#include "GlobalVariables.h"


WifiManagerWrapper WifiWrapper;
NtpServer timeServer;
TM1637Wrapper ClockDisplay;
CSE_MillisTimer secondTimer(1000);  // Create a timer with a time period of 1000 ms.
LedStrip AlarmLeds;
RotaryEncoder Encoder;
DfPlayerMiniWrapper Dfplayer;

// No syncing between 6am and 11am
constexpr CustomTime sync_times[] = {
  { 03, 03, 30 },
  { 11, 03, 30 },
  { 19, 03, 30 }
};
// constexpr CustomTime sync_times{ 17, 31, 00 };  // Formatted in HH, mm, ss

constexpr uint32_t ALARM_SYNC_BLOCK_SECONDS = 5 * 60;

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
  secondTimer.start(true);  // Start the timer and set the start state to true.
}

// the loop function runs over and over again forever
void loop() {
  uint8_t weekday = current_time.tm_wday;  // 0 = Sunday ... 6 = Saturday
  uint8_t weekday_monday_first = (weekday + 6) % 7;
  checkSynchronization(weekday_monday_first);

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

  if (secondTimer.isElapsed()) {
    secondTimer.start();
    // Add one second
    time_t rawTime = mktime(&current_time);
    rawTime++;
    localtime_r(&rawTime, &current_time);
    Serial.println(current_time.tm_hour * 10000 + current_time.tm_min * 100 + current_time.tm_sec * 1);
  }

  ClockDisplay.loop(current_time);
  AlarmLeds.loop();
  Encoder.rotary_loop();
  Dfplayer.loop();
}

void checkSynchronization(uint8_t weekday_monday_first) {
  constexpr uint8_t sync_time_count = sizeof(sync_times) / sizeof(sync_times[0]);

  for (int i = 0; i < sync_time_count; i++) {
    if (current_time.tm_hour == sync_times[i].hours && current_time.tm_min == sync_times[i].minutes && current_time.tm_sec == sync_times[i].seconds) {

      bool near_alarm = false;

      if (alarm_on[weekday_monday_first]) {
        int now = current_time.tm_hour * 3600 + current_time.tm_min * 60 + current_time.tm_sec;

        int alarm = alarm_times[weekday_monday_first].hours * 3600 + alarm_times[weekday_monday_first].minutes * 60 + alarm_times[weekday_monday_first].seconds;

        int diff = abs(now - alarm);
        diff = min(diff, 86400 - diff);

        near_alarm = diff <= ALARM_SYNC_BLOCK_SECONDS;
      }

      if (!near_alarm) {
        current_time = timeServer.get_updated_time();
        secondTimer.start(true);
      }
    }
  }
}