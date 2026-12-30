#pragma once
// Earthquake records and the sums done on them.
#include <Arduino.h>
#include <math.h>
#include <time.h>
#include "map_data.h"

static constexpr int WORLD_MAX = 150, NEAR_MAX = 60;

// Weather from Open-Meteo, kept in Celsius and km/h.
struct Weather {
  bool ready = false;
  float temp = 0, feels = 0, wind = 0, windFrom = 0;
  int humidity = 0, code = 0;
  bool day = true;
  struct Day { int code = 0, rain = 0, weekday = 0; float high = 0, low = 0; } days[4];
};

struct Quake {
  float lat = 0, lon = 0, mag = -9, depth = 0;
  uint32_t time = 0;
  bool tsunami = false;
  char place[46] = {};
};

struct Feed {
  // Counts for the activity bars, oldest first, and the largest quake in each.
  uint16_t hours[12] = {}, days[7] = {};  // two-hour and one-day steps
  float hoursMax[12] = {}, daysMax[7] = {};
  uint32_t fetched = 0;
  int count = 0;       // records kept, newest first
  int week = 0;        // world feed: events in the past week
  int day = 0;         // world feed: events in the past day
  Quake strongest;     // largest in the whole download
};

static inline float kmBetween(float la1, float lo1, float la2, float lo2) {
  const float r = PI / 180.0f;
  const float a = sinf((la2 - la1) * r / 2), b = sinf((lo2 - lo1) * r / 2);
  const float h = a * a + cosf(la1 * r) * cosf(la2 * r) * b * b;
  return 12742.0f * asinf(min(1.0f, sqrtf(h)));
}
static inline float bearingTo(float la1, float lo1, float la2, float lo2) {
  const float r = PI / 180.0f, d = (lo2 - lo1) * r;
  const float y = sinf(d) * cosf(la2 * r);
  const float x = cosf(la1 * r) * sinf(la2 * r) - sinf(la1 * r) * cosf(la2 * r) * cosf(d);
  return fmodf(atan2f(y, x) / r + 360.0f, 360.0f);
}
static inline const char *compassName(float degrees_) {
  static const char *const N[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return N[((int)((degrees_ + 22.5f) / 45.0f)) & 7];
}
static inline bool mapBit(const uint8_t *map, int i) { return pgm_read_byte(map + (i >> 3)) & (1 << (i & 7)); }
static inline int wrapCell(int x, int w) { x %= w; return x < 0 ? x + w : x; }
static inline bool landAt(float lat, float lon) {
  const int y = constrain((int)((90.0f - lat) * LAND_H / 180.0f), 0, LAND_H - 1);
  return mapBit(LAND_BITS, y * LAND_W + wrapCell((int)floorf((lon + 180.0f) * LAND_W / 360.0f), LAND_W));
}
// Smoothed between map cells (0..1), so close-up coastlines are not blocky.
static inline float landSmooth(float lat, float lon) {
  const float fy = (90.0f - lat) * LAND_H / 180.0f - 0.5f, fx = (lon + 180.0f) * LAND_W / 360.0f - 0.5f;
  const int x = (int)floorf(fx), y = (int)floorf(fy);
  const float u = fx - x, v = fy - y;
  auto at = [](int cx, int cy) -> float {
    return mapBit(LAND_BITS, constrain(cy, 0, LAND_H - 1) * LAND_W + wrapCell(cx, LAND_W)) ? 1.0f : 0.0f;
  };
  return (at(x, y) * (1 - u) + at(x + 1, y) * u) * (1 - v) + (at(x, y + 1) * (1 - u) + at(x + 1, y + 1) * u) * v;
}
static inline bool plateAt(float lat, float lon) {
  const int y = constrain((int)((90.0f - lat) * PLATE_H / 180.0f), 0, PLATE_H - 1);
  return mapBit(PLATE_BITS, y * PLATE_W + wrapCell((int)floorf((lon + 180.0f) * PLATE_W / 360.0f), PLATE_W));
}
static inline float plateKm(float lat, float lon, float &bearing) {
  float best = 1e9f, bla = lat, blo = lon;
  for (int i = 0; i < PLATE_POINTS; i++) {
    const float a = (int16_t)pgm_read_word(&PLATE_POINT[i][0]) / 100.0f;
    const float o = (int16_t)pgm_read_word(&PLATE_POINT[i][1]) / 100.0f;
    const float d = kmBetween(lat, lon, a, o);
    if (d < best) { best = d; bla = a; blo = o; }
  }
  bearing = bearingTo(lat, lon, bla, blo);
  return best;
}
// USGS writes "12 km NE of Ferndale, California": split off the distance part.
static inline void splitPlace(const char *place, char *lead, size_t leadSize, const char *&name) {
  const char *of = strstr(place, " of ");
  lead[0] = 0;
  name = place;
  if (of && isdigit((uint8_t)place[0]) && (size_t)(of - place) + 4 < leadSize) {
    memcpy(lead, place, of - place + 3);
    lead[of - place + 3] = 0;
    name = of + 4;
  }
}
static inline void agoText(char *out, size_t size, uint32_t then, time_t now) {
  const long s = max(0L, (long)(now - (time_t)then));
  if (s < 90) strlcpy(out, "just now", size);
  else if (s < 5400) snprintf(out, size, "%ld min ago", (s + 30) / 60);
  else if (s < 36 * 3600L) snprintf(out, size, "%ld hr ago", (s + 1800) / 3600);
  else snprintf(out, size, "%ld days ago", (s + 43200) / 86400);
}
