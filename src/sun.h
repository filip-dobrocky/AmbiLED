#pragma once
#include <math.h>

// Location for sunrise/sunset; set in platformio.ini (defaults: Brno, CZ)
#ifndef LATITUDE
#define LATITUDE 49.195
#endif
#ifndef LONGITUDE
#define LONGITUDE 16.608
#endif

// Sunrise/sunset ("Almanac for Computers" algorithm, zenith 90.833deg).
// yday: 0-based day of year, tzHours: UTC offset incl. DST.
// Returns local minutes of day, or -1 if the sun doesn't rise/set.
inline int sunEvent(int yday, bool rise, double tzHours, double lat = LATITUDE, double lon = LONGITUDE) {
  const double D = 3.14159265358979 / 180;
  double lngHour = lon / 15;
  double t = (yday + 1) + ((rise ? 6 : 18) - lngHour) / 24;
  double M = 0.9856 * t - 3.289;
  double L = fmod(M + 1.916 * sin(M * D) + 0.020 * sin(2 * M * D) + 282.634 + 360, 360);
  double RA = fmod(atan(0.91764 * tan(L * D)) / D + 360, 360);
  RA += floor(L / 90) * 90 - floor(RA / 90) * 90;
  RA /= 15;
  double sinDec = 0.39782 * sin(L * D);
  double cosDec = cos(asin(sinDec));
  double cosH = (cos(90.833 * D) - sinDec * sin(lat * D)) / (cosDec * cos(lat * D));
  if (cosH > 1 || cosH < -1) return -1;
  double H = (rise ? 360 - acos(cosH) / D : acos(cosH) / D) / 15;
  double UT = fmod(H + RA - 0.06571 * t - 6.622 - lngHour + 48, 24);
  return (int)lround(fmod(UT + tzHours + 24, 24) * 60);
}
