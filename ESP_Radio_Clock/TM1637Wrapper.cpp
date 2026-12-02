#include "TM1637Wrapper.h"
#include <TM1637Display.h>
#include "GlobalVariables.h"

// Module connection pins (Digital Pins)
#define CLK 0
#define DIO 2

TM1637Display display(CLK, DIO);  //set up the 4-Digit Display.

extern GlobalStates global_state;
extern ConfigStates config_state;
extern uint8_t LedBrightness;
extern uint8_t clockBrightness;
extern uint8_t soundVolume;

extern CustomTime alarm_times[7];
extern bool alarm_on[7];

const uint8_t SEG_ON[] = {
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,  // O
  SEG_E | SEG_C | SEG_G,                          // n
  0x00,
  0x00
};

const uint8_t SEG_OFF[] = {
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,  // O
  SEG_A | SEG_F | SEG_G | SEG_E,                  // F
  SEG_A | SEG_F | SEG_G | SEG_E,                  // F
  0x00
};

void TM1637Wrapper::setup() {
  display.setBrightness(clockBrightness);  //set the diplay to maximum brightness
}

void TM1637Wrapper::set_time(uint8_t hour, uint8_t minutes, uint8_t seconds) {
  uint16_t timeValue = hour * 100 + minutes;
  if (seconds % 2 == 0) {
    display.showNumberDecEx(timeValue, 0b00000000, true);
  } else {
    display.showNumberDecEx(timeValue, 0b01000000, true);
  }
}

void TM1637Wrapper::loop(tm current_time) {
  switch (global_state) {
    case clock_config:
      if (config_state == config_alarm_sound_volume) {
        display.showNumberDecEx(soundVolume, 0b00000000, true);
      } else if (config_state == config_alarm_clock_brightness) {
        display.showNumberDecEx(clockBrightness, 0b00000000, true);
      } else if (config_state == config_alarm_led_brightness) {
        display.showNumberDecEx(LedBrightness, 0b00000000, true);
      } else {
        int day_number = int(config_state / 3);

        if (config_state % 3 == 2) {
          if (alarm_on[day_number]) {
            display.setSegments(SEG_ON);
          } else {
            display.setSegments(SEG_OFF);
          }

        } else {
          int day_number = int(config_state / 3);
          set_time(
            alarm_times[day_number].hours,
            alarm_times[day_number].minutes,
            1);
        }
      }
      break;
    case clock_on:
    default:
      set_time(current_time.tm_hour, current_time.tm_min, current_time.tm_sec);
      break;
  }
}



void TM1637Wrapper::updateBrightness() {
  display.setBrightness(clockBrightness);  //set the diplay to maximum brightness
}
