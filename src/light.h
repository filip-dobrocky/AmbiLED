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

inline RGB hexToRGB(uint32_t c) { return {(c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f}; }

// Share of the morning colour for a minute of day (rest is evening colour):
// full morning 05:00-11:00, easing toward evening through the afternoon,
// pure evening colour from sunset through the night.
inline float autoMix(int m, int sunset) {
  const int x[] = {0, 240, 300, 660, sunset - 60, sunset, 1440};
  const float w[] = {0, 0, 1, 1, 0.6f, 0, 0};
  for (int i = 1; i < 7; i++)
    if (m < x[i]) return w[i - 1] + (w[i] - w[i - 1]) * (m - x[i - 1]) / float(x[i] - x[i - 1]);
  return 0;
}

inline RGB autoColor(int m, int sunset, uint32_t morning, uint32_t evening) {
  float w = autoMix(m, sunset);
  RGB a = hexToRGB(morning), b = hexToRGB(evening);
  return {b.r + (a.r - b.r) * w, b.g + (a.g - b.g) * w, b.b + (a.b - b.b) * w};
}

// Wake-up ramp, p = 0..1: deep orange and dim -> cold and bright.
inline float alarmKelvin(float p) { return 1800 + 3700 * p; }
inline float alarmLevel(float p) { return p * p; }
