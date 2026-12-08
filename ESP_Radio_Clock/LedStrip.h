#ifndef LEDSTRIP_H
#define LEDSTRIP_H
#include <time.h>

class LedStrip {
public:
  void setup();
  void loop(tm current_time);
  void updateBrightness();


private:
  void setAlarm();
};

#endif