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
  near(sunEvent(171, true, 2), 4 * 60 + 48, "Jun21 rise");
  near(sunEvent(171, false, 2), 21 * 60 + 2, "Jun21 set");
  near(sunEvent(354, true, 1), 7 * 60 + 45, "Dec21 rise");
  near(sunEvent(354, false, 1), 15 * 60 + 57, "Dec21 set");

  int set = 16 * 60;
  RGB morning = autoColor(7 * 60, set), evening = autoColor(20 * 60, set);
  assert(morning.b > 0.9f);
  assert(evening.b == 0);
  assert(autoColor(17 * 60, 17 * 60).b == 0);
  assert(alarmLevel(0) == 0 && alarmLevel(1) == 1);
  puts("ok");
}
