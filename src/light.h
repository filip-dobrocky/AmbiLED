#pragma once
#include <math.h>
#include <stdint.h>

struct RGB { float r, g, b; };  // 0..1

// Tanner Helland blackbody approximation, 1000..12000 K
inline RGB kelvinToRGB(float k) {
  float t = k / 100, r, g, b;
  auto c = [](float v) { return v < 0 ? 0.f : v > 255 ? 255.f : v; };
  r = t <= 66 ? 255 : c(329.698727f * powf(t - 60, -0.1332047592f));
  g = t <= 66 ? c(99.4708025861f * logf(t) - 161.1195681661f)
              : c(288.1221695283f * powf(t - 60, -0.0755148492f));
  b = t >= 66 ? 255 : t <= 19 ? 0 : c(138.5177312231f * logf(t - 10) - 305.0447927307f);
  return {r / 255, g / 255, b / 255};
}

// Colour temperature for a minute of day: cold morning, neutral day, warm evening.
// Evening is anchored to sunset; night stays at candle light.
inline float autoKelvin(int m, int sunset) {
  const int x[] = {0, 240, 300, 660, sunset - 60, sunset, sunset + 90, 1440};
  const float k[] = {1800, 1800, 6500, 6500, 4500, 2700, 1900, 1800};
  for (int i = 1; i < 8; i++)
    if (m < x[i]) return k[i - 1] + (k[i] - k[i - 1]) * (m - x[i - 1]) / float(x[i] - x[i - 1]);
  return 1800;
}

inline RGB autoColor(int m, int sunset) {
  RGB c = kelvinToRGB(autoKelvin(m, sunset));
  if (m >= sunset || m < 240) c.b = 0;  // no blue light after sunset
  return c;
}

// Wake-up ramp, p = 0..1: deep orange and dim -> cold and bright.
inline float alarmKelvin(float p) { return 1800 + 3700 * p; }
inline float alarmLevel(float p) { return p * p; }
