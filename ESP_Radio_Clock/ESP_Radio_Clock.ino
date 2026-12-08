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

// Structures to handle alarm triggering
tm previous_time = {};
bool alarmTriggeredToday[7] = { false };
int lastAlarmDay = -1;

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
  previous_time = current_time;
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

  checkAlarm();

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

void checkAlarm() {
  uint8_t weekday = current_time.tm_wday;  // 0 = Sunday ... 6 = Saturday
  uint8_t weekday_monday_first = (weekday + 6) % 7;

  // On day change reset all alarm triggers
  if (lastAlarmDay != current_time.tm_yday) {
    for (int i = 0; i < 7; i++) {
      alarmTriggeredToday[i] = false;
    }

    lastAlarmDay = current_time.tm_yday;
  }

  // Create copies so the structures are not altered by mktime
  tm previous_tm = previous_time;
  tm current_tm = current_time;
  time_t previous_timestamp = mktime(&previous_tm);
  time_t current_timestamp = mktime(&current_tm);

  // Check if we are past the previous time that we checked alarm crossing and the alarm has not already triggered today
  if (current_timestamp > previous_timestamp && !alarmTriggeredToday[weekday_monday_first] && alarm_on[weekday_monday_first]) {
    // Calculate today's alarm timestamp
    tm alarm_tm = current_time;

    alarm_tm.tm_hour = alarm_times[weekday_monday_first].hours;
    alarm_tm.tm_min = alarm_times[weekday_monday_first].minutes;
    alarm_tm.tm_sec = alarm_times[weekday_monday_first].seconds;
    alarm_tm.tm_isdst = -1;

    time_t alarm_timestamp = mktime(&alarm_tm);

    // Check whether we crossed the alarm timestamp
    if (previous_timestamp < alarm_timestamp && current_timestamp >= alarm_timestamp) {
      //Turn Alarm on
      Serial.println("Alarm should go off here");
      Dfplayer.playRandomAlarm();
      alarmTriggeredToday[weekday_monday_first] = true;
    }
  }
  previous_time = current_time;
}