// g++ -std=c++17 -I../src test_logic.cpp -o test_logic && ./test_logic
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "sun.h"
#include "light.h"

static void near(int got, int want, const char *what) {
  printf("%s %02d:%02d (want ~%02d:%02d)\n", what, got / 60, got % 60, want / 60, want % 60);
  assert(abs(got - want) <= 3);
}

int main() {
  // Brno, timeanddate.com 2026
  const double LAT = 49.195, LON = 16.608;
  near(sunEvent(171, true, 2, LAT, LON), 4 * 60 + 48, "Jun21 rise");
  near(sunEvent(171, false, 2, LAT, LON), 21 * 60 + 2, "Jun21 set");
  near(sunEvent(354, true, 1, LAT, LON), 7 * 60 + 45, "Dec21 rise");
  near(sunEvent(354, false, 1, LAT, LON), 15 * 60 + 57, "Dec21 set");

  int set = 16 * 60;
  const uint32_t MORNING = 0xFFFEFA, EVENING = 0xFF9000;
  assert(autoColor(7 * 60, set, MORNING, EVENING).b > 0.9f);
  assert(autoColor(set, set, MORNING, EVENING).b == 0);       // no blue from sunset
  assert(autoColor(23 * 60, set, MORNING, EVENING).b == 0);
  assert(autoColor(3 * 60, set, MORNING, EVENING).b == 0);
  float mid = autoColor(13 * 60, set, MORNING, EVENING).b;     // afternoon blends
  assert(mid > 0 && mid < 0.98f);
  assert(alarmLevel(0) == 0 && alarmLevel(1) == 1);
  puts("ok");
}
