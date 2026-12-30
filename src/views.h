#pragma once
// Everything drawn on the two round screens.
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans24pt7b.h>
#include <Fonts/FreeSansBoldOblique9pt7b.h>
#include <Fonts/FreeSansBoldOblique12pt7b.h>
#include <Fonts/FreeSansBoldOblique24pt7b.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoBold24pt7b.h>
#include <Fonts/FreeSerifBold9pt7b.h>
#include <Fonts/FreeSerifBold12pt7b.h>
#include <Fonts/FreeSerifBold24pt7b.h>
#include <Fonts/FreeSerifBoldItalic9pt7b.h>
#include <Fonts/FreeSerifBoldItalic12pt7b.h>
#include <Fonts/FreeSerifBoldItalic24pt7b.h>
#include "quakes.h"
#include "band_canvas.h"

// Rotate keeps the number 0 so that new screens can be added after the others.
enum View { VIEW_ROTATE, VIEW_LATEST, VIEW_GLOBE, VIEW_NEARBY, VIEW_DRUM, VIEW_DAY,
            VIEW_STRONGEST, VIEW_DEPTH, VIEW_PLATES, VIEW_WAVES, VIEW_WEATHER, VIEW_ACTIVITY, VIEW_SECTION, VIEW_END };
static constexpr int ALL_VIEWS = ((1 << VIEW_END) - 1) & ~(1 << VIEW_ROTATE);
enum Theme { THEME_STATION, THEME_CONTROL, THEME_MAGMA, THEME_OCEAN, THEME_MINIMAL, THEME_PAPER, THEME_SKY, THEME_COUNT };
enum Season { SPRING, SUMMER, AUTUMN, WINTER };

struct Look {
  bool clock24 = false, motion = true, miles = true;
};
struct Frame {
  Look look;
  time_t now = 0;
  uint32_t ms = 0;            // 0 when animation is off
  float lat = 0, lon = 0;
  const Feed *world = nullptr, *near = nullptr;
  const Quake *worldList = nullptr, *nearList = nullptr;
  int nearKm = 500;
  float minMag = 2.5f;
  float plateDistance = -1, plateBearing = 0;
  bool alert = false;
  Quake alertQuake;
  char address[24] = "";
  const char *note = "", *nearNote = "";
  const Weather *weather = nullptr;
};

static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
struct Palette { uint16_t sky, ink, muted, accent, line, land, sea, hot; };
static const Palette PALETTES[THEME_COUNT] = {
    // sky            ink                 muted               accent              line              land              sea               hot
    {rgb(14, 14, 18), rgb(240, 236, 224), rgb(146, 140, 128), rgb(255, 184, 70), rgb(70, 62, 50), rgb(104, 88, 62), rgb(24, 26, 34), rgb(255, 92, 70)},
    {rgb(2, 12, 6), rgb(190, 255, 200), rgb(88, 160, 108), rgb(90, 255, 140), rgb(24, 70, 40), rgb(34, 110, 60), rgb(4, 24, 14), rgb(255, 210, 70)},
    {rgb(18, 4, 2), rgb(255, 236, 214), rgb(178, 120, 100), rgb(255, 130, 30), rgb(100, 36, 16), rgb(104, 40, 26), rgb(34, 10, 8), rgb(255, 224, 90)},
    {rgb(3, 16, 34), rgb(230, 250, 255), rgb(120, 170, 196), rgb(70, 226, 220), rgb(20, 70, 104), rgb(46, 118, 112), rgb(6, 34, 66), rgb(255, 140, 110)},
    {rgb(0, 0, 0), rgb(238, 238, 238), rgb(128, 128, 128), rgb(255, 255, 255), rgb(56, 56, 56), rgb(74, 74, 74), rgb(14, 14, 14), rgb(255, 80, 70)},
    {rgb(236, 228, 208), rgb(34, 30, 28), rgb(112, 102, 90), rgb(160, 44, 28), rgb(186, 172, 146), rgb(170, 152, 116), rgb(222, 214, 194), rgb(190, 30, 20)},
    {rgb(8, 12, 30), rgb(232, 240, 255), rgb(130, 150, 190), rgb(140, 200, 255), rgb(34, 48, 86), rgb(58, 72, 110), rgb(14, 22, 48), rgb(255, 120, 100)}};  // replaced by season
// Living Sky: one set of colours for each season, by day and by night. The day
// skies are kept deep, because pale screens blink when they are animated.
static const Palette SKIES[4][2] = {
    {{rgb(46, 108, 128), rgb(255, 255, 255), rgb(200, 228, 224), rgb(255, 196, 218), rgb(96, 152, 160), rgb(66, 122, 66), rgb(30, 80, 108), rgb(255, 214, 64)},
     {rgb(16, 14, 34), rgb(240, 234, 255), rgb(156, 140, 184), rgb(255, 160, 200), rgb(52, 46, 86), rgb(46, 84, 58), rgb(22, 22, 48), rgb(255, 220, 90)}},
    {{rgb(20, 104, 160), rgb(255, 255, 255), rgb(196, 226, 244), rgb(255, 222, 70), rgb(72, 144, 196), rgb(56, 122, 54), rgb(10, 70, 118), rgb(255, 134, 70)},
     {rgb(6, 16, 36), rgb(236, 246, 255), rgb(128, 156, 186), rgb(214, 255, 110), rgb(28, 54, 88), rgb(30, 70, 44), rgb(10, 28, 58), rgb(255, 130, 80)}},
    {{rgb(128, 74, 44), rgb(255, 244, 228), rgb(236, 210, 182), rgb(255, 196, 60), rgb(170, 112, 72), rgb(168, 116, 54), rgb(82, 46, 34), rgb(255, 240, 160)},
     {rgb(24, 12, 14), rgb(255, 232, 210), rgb(178, 134, 112), rgb(255, 150, 40), rgb(80, 40, 30), rgb(92, 52, 24), rgb(38, 18, 22), rgb(255, 90, 60)}},
    {{rgb(44, 76, 112), rgb(255, 255, 255), rgb(200, 216, 232), rgb(170, 232, 255), rgb(96, 128, 164), rgb(100, 124, 148), rgb(30, 56, 88), rgb(255, 146, 116)},
     {rgb(8, 12, 30), rgb(232, 240, 255), rgb(130, 150, 190), rgb(140, 200, 255), rgb(34, 48, 86), rgb(58, 72, 110), rgb(14, 22, 48), rgb(255, 120, 100)}}};
static int SEASON = WINTER;
static bool NIGHT = true;
static int THEME = THEME_STATION;
static uint16_t SKY, INK, MUTED, ACCENT, LINE, LAND, SEA, HOT;
static inline void useTheme(int theme, int season = WINTER, bool night = true) {
  THEME = theme; SEASON = season; NIGHT = night;
  const Palette &p = theme == THEME_SKY ? SKIES[season][night] : PALETTES[theme];
  SKY = p.sky; INK = p.ink; MUTED = p.muted; ACCENT = p.accent; LINE = p.line; LAND = p.land; SEA = p.sea; HOT = p.hot;
}
// Calendar seasons, turned round south of the equator.
static inline int seasonAt(time_t when, float lat) {
  struct tm t;
  localtime_r(&when, &t);
  const int north = ((t.tm_mon + 10) % 12) / 3;  // March starts spring
  return lat < 0 ? (north + 2) % 4 : north;
}
// True while the sun is below the horizon at this place.
static inline bool sunDown(time_t when, float lat, float lon) {
  const double r = 3.14159265358979 / 180.0, d = when / 86400.0 - 10957.5;
  const double mean = 280.46 + 0.9856474 * d, g = (357.528 + 0.9856003 * d) * r;
  const double along = (mean + 1.915 * sin(g) + 0.020 * sin(2 * g)) * r, tilt = 23.439 * r;
  const double dec = asin(sin(tilt) * sin(along)), ra = atan2(cos(tilt) * sin(along), cos(along));
  const double hour = fmod(280.46061837 + 360.98564736629 * d + lon, 360.0) * r - ra;
  return sin(lat * r) * sin(dec) + cos(lat * r) * cos(dec) * cos(hour) < sin(-0.833 * r);
}
static inline void tint(uint16_t *px, int count, int scheme) {  // 0 full color, 1 amber, 2 red
  if (!scheme) return;
  for (int i = 0; i < count; i++) {
    const uint16_t c = px[i];
    const int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
    const int y = (r * 77 + g * 150 + b * 29) >> 8;
    px[i] = scheme == 1 ? rgb(y, y * 5 / 8, 0) : rgb(y, 0, 0);
  }
}
static uint16_t blend(uint16_t a, uint16_t b, float f) {
  f = constrain(f, 0.0f, 1.0f);
  const int r = (a >> 11) + (int)(((b >> 11) - (a >> 11)) * f);
  const int g = ((a >> 5) & 63) + (int)((((b >> 5) & 63) - ((a >> 5) & 63)) * f);
  const int bl = (a & 31) + (int)(((b & 31) - (a & 31)) * f);
  return (r << 11) | (g << 5) | bl;
}

// ==== Text ====
// Each theme has its own lettering.
static const GFXfont *fontSmall() {
  static const GFXfont *const F[THEME_COUNT] = {&FreeSansBold9pt7b, &FreeMonoBold9pt7b, &FreeSansBoldOblique9pt7b, &FreeSansBold9pt7b, &FreeSans9pt7b, &FreeSerifBold9pt7b, &FreeSerifBoldItalic9pt7b};
  return F[THEME];
}
static const GFXfont *fontMid() {
  static const GFXfont *const F[THEME_COUNT] = {&FreeSansBold12pt7b, &FreeMonoBold12pt7b, &FreeSansBoldOblique12pt7b, &FreeSansBold12pt7b, &FreeSans12pt7b, &FreeSerifBold12pt7b, &FreeSerifBoldItalic12pt7b};
  return F[THEME];
}
static const GFXfont *fontBig() {
  static const GFXfont *const F[THEME_COUNT] = {&FreeSansBold24pt7b, &FreeMonoBold24pt7b, &FreeSansBoldOblique24pt7b, &FreeSansBold24pt7b, &FreeSans24pt7b, &FreeSerifBold24pt7b, &FreeSerifBoldItalic24pt7b};
  return F[THEME];
}
static int textWidth(Adafruit_GFX &t, const char *s, const GFXfont *font, int size = 1) {
  int16_t x1, y1;
  uint16_t w, h;
  t.setFont(font);
  t.setTextSize(size);
  t.setTextWrap(false);
  t.getTextBounds(s, 0, 100, &x1, &y1, &w, &h);
  t.setFont(nullptr);
  t.setTextSize(1);
  return w;
}
// y is the baseline for proportional fonts, and the middle-bottom for the small one.
static void center(Adafruit_GFX &t, const char *s, int y, const GFXfont *font, uint16_t color, int cx = 120) {
  const int w = textWidth(t, s, font);
  t.setFont(font);
  t.setTextColor(color);
  t.setCursor(cx - w / 2, font ? y : y - 7);
  t.print(s);
  t.setFont(nullptr);
}
// The largest of three sizes that fits, cut short as a last resort.
static void fitted(Adafruit_GFX &t, const char *s, int y, int width, uint16_t color) {
  if (textWidth(t, s, fontMid()) <= width) { center(t, s, y, fontMid(), color); return; }
  if (textWidth(t, s, fontSmall()) <= width) { center(t, s, y, fontSmall(), color); return; }
  char cut[48];
  strlcpy(cut, s, sizeof(cut));
  size_t n = strlen(cut);
  while (n && textWidth(t, cut, nullptr) > width) cut[--n] = 0;
  center(t, cut, y, nullptr, color);
}
// A headline figure, stepping down if it is too wide for the circle.
static void headline(Adafruit_GFX &t, const char *s, int y, uint16_t color) {
  if (textWidth(t, s, fontBig()) <= 160) center(t, s, y, fontBig(), color);
  else fitted(t, s, y, 160, color);
}
static void clockText(char *out, size_t size, time_t when, const Look &look, bool suffix = true) {
  struct tm t;
  localtime_r(&when, &t);
  if (look.clock24) snprintf(out, size, "%02d:%02d", t.tm_hour, t.tm_min);
  else snprintf(out, size, suffix ? "%d:%02d %s" : "%d:%02d", t.tm_hour % 12 ? t.tm_hour % 12 : 12, t.tm_min, t.tm_hour < 12 ? "AM" : "PM");
}
static void distanceText(char *out, size_t size, float km, const Look &look) {
  snprintf(out, size, "%ld %s", lroundf(look.miles ? km * 0.621371f : km), look.miles ? "mi" : "km");
}
static void radial(Adafruit_GFX &t, float a, int from, int to, uint16_t color) {
  t.drawLine(120 + lroundf(sinf(a) * from), 120 - lroundf(cosf(a) * from),
             120 + lroundf(sinf(a) * to), 120 - lroundf(cosf(a) * to), color);
}
// One small seasonal shape: blossom, sun spark, leaf or snowflake.
static void motif(Adafruit_GFX &t, int x, int y, int season, int size) {
  if (season == SPRING) {
    for (int i = 0; i < 5; i++) {
      const float a = i * 2 * PI / 5;
      t.fillCircle(x + lroundf(sinf(a) * size * 0.7f), y - lroundf(cosf(a) * size * 0.7f), size / 2, rgb(255, 176, 208));
    }
    t.fillCircle(x, y, size / 3, rgb(255, 224, 90));
  } else if (season == SUMMER) {
    t.fillCircle(x, y, size / 3, ACCENT);
    t.drawFastHLine(x - size, y, size * 2 + 1, ACCENT);
    t.drawFastVLine(x, y - size, size * 2 + 1, ACCENT);
  } else if (season == AUTUMN) {
    const uint16_t c = (x + y) % 3 == 0 ? rgb(196, 62, 30) : (x + y) % 3 == 1 ? rgb(232, 130, 30) : rgb(240, 186, 50);
    t.fillTriangle(x - size, y, x, y - size * 2 / 3, x + size, y, c);
    t.fillTriangle(x - size, y, x, y + size * 2 / 3, x + size, y, c);
    t.drawLine(x - size, y, x - size - 2, y + 2, c);
  } else {
    const uint16_t c = rgb(232, 244, 255);
    t.drawFastHLine(x - size, y, size * 2 + 1, c);
    t.drawLine(x - size / 2, y - size + 1, x + size / 2, y + size - 1, c);
    t.drawLine(x + size / 2, y - size + 1, x - size / 2, y + size - 1, c);
  }
}
// Every picture starts here: paint the background, then the theme's frame.
static void rim(Adafruit_GFX &t) {
  t.fillScreen(SKY);
#ifndef BARE
  if (THEME == THEME_STATION) {  // an instrument dial with amber graduations
    t.drawCircle(120, 120, 119, LINE);
    for (int i = 0; i < 120; i++) radial(t, i * PI / 60, i % 10 ? 114 : 110, 117, i % 10 ? LINE : ACCENT);
  } else if (THEME == THEME_CONTROL) {  // four bright brackets and crosshairs
    for (int q = 0; q < 4; q++)
      for (int d = 12; d <= 78; d++) {
        const float a = (q * 90 + d) * PI / 180;
        radial(t, a, 112, 117, blend(SKY, ACCENT, 0.75f));
      }
    for (int q = 0; q < 4; q++) radial(t, q * PI / 2, 109, 119, ACCENT);
  } else if (THEME == THEME_MAGMA) {  // molten ring with cracks
    for (int r = 119; r >= 111; r -= 2) t.fillCircle(120, 120, r, blend(rgb(255, 190, 40), rgb(120, 20, 4), (119 - r) / 8.0f));
    t.fillCircle(120, 120, 110, SKY);
    for (int i = 0; i < 46; i++) radial(t, i * 2 * PI / 46 + (i % 3) * 0.04f, 110 - (i * 7) % 3, 114 + (i * 5) % 5, SKY);
  } else if (THEME == THEME_OCEAN) {  // two rings of swell
    for (int ring = 0; ring < 2; ring++) {
      int px = 0, py = 0;
      for (int d = 0; d <= 360; d += 3) {
        const float a = d * PI / 180, r = 115.5f - ring * 4 + 2.6f * sinf(a * 18 + ring * 1.6f);
        const int x = 120 + lroundf(sinf(a) * r), y = 120 - lroundf(cosf(a) * r);
        if (d) t.drawLine(px, py, x, y, ring ? LINE : ACCENT);
        px = x; py = y;
      }
    }
  } else if (THEME == THEME_PAPER) {  // a printed chart border
    for (int r = 117; r <= 119; r++) t.drawCircle(120, 120, r, INK);
    t.drawCircle(120, 120, 112, INK);
    for (int i = 0; i < 72; i++) radial(t, i * PI / 36, 112, i % 2 ? 114 : 117, INK);
  } else if (THEME == THEME_SKY) {  // a wreath of the season
    t.drawCircle(120, 120, 114, LINE);
    for (int i = 0; i < 16; i++) {
      const float a = (i + 0.5f) * PI / 8;
      motif(t, 120 + lroundf(sinf(a) * 114), 120 - lroundf(cosf(a) * 114), SEASON, 4);
    }
  }
#endif
}
static uint16_t magColor(float mag) { return mag >= 6 ? HOT : mag >= 4.5f ? ACCENT : INK; }
static int magRadius(float mag) { return constrain((int)lroundf((mag - 1.0f) * 1.3f), 1, 10); }
static void quakeDot(Adafruit_GFX &t, int x, int y, const Quake &q, const Frame &f) {
  const int r = magRadius(q.mag);
  t.fillCircle(x, y, r, magColor(q.mag));
  t.drawCircle(x, y, r, SKY);
  if (f.ms && f.now - (time_t)q.time < 3600) t.drawCircle(x, y, r + 2 + (f.ms / 250) % 6, magColor(q.mag));
}
static void waiting(Adafruit_GFX &t, const char *what, const char *note) {
  rim(t);
  center(t, what, 118, &FreeSansBold9pt7b, ACCENT);
  center(t, "waiting for USGS data", 142, nullptr, MUTED);
  center(t, note, 160, nullptr, INK);
}
static bool haveWorld(const Frame &f) { return f.world && f.world->fetched && f.world->count; }

// ==== Maps ====
static constexpr int GLOBE_R = 86, FLAT_R = 86;
static float globeLat[GLOBE_R * 2 + 1];
static int16_t globeLon[GLOBE_R + 1][GLOBE_R + 1];  // hundredths of a degree from the middle
static void buildGlobe() {
  for (int dy = -GLOBE_R; dy <= GLOBE_R; dy++) globeLat[dy + GLOBE_R] = asinf(-dy / (float)GLOBE_R) * 180.0f / PI;
  for (int y = 0; y <= GLOBE_R; y++)
    for (int x = 0; x <= GLOBE_R; x++) {
      const int zz = GLOBE_R * GLOBE_R - x * x - y * y;
      globeLon[y][x] = zz < 0 ? -1 : (int16_t)lroundf(atan2f(x, sqrtf(zz)) * 18000.0f / PI);
    }
}
static bool onGlobe(float lat, float lon, float middle, int &x, int &y) {
  const float r = PI / 180.0f, d = (lon - middle) * r;
  if (cosf(d) < 0) return false;
  x = 120 + lroundf(GLOBE_R * cosf(lat * r) * sinf(d));
  y = 120 - lroundf(GLOBE_R * sinf(lat * r));
  return true;
}
static void globe(Adafruit_GFX &t, float middle) {
  BandCanvas &band = static_cast<BandCanvas &>(t);
  for (int dy = -GLOBE_R; dy <= GLOBE_R; dy++) {
    if (!band.has(120 + dy)) continue;
    const float lat = globeLat[dy + GLOBE_R];
    for (int dx = -GLOBE_R; dx <= GLOBE_R; dx++) {
      const int16_t off = globeLon[abs(dy)][abs(dx)];
      if (off < 0) continue;
      const float lon = middle + (dx < 0 ? -off : off) / 100.0f;
      const float edge = (dx * dx + dy * dy) / (float)(GLOBE_R * GLOBE_R);
      uint16_t c = plateAt(lat, lon) ? blend(SEA, HOT, 0.55f) : landAt(lat, lon) ? LAND : SEA;
      t.drawPixel(120 + dx, 120 + dy, blend(c, SKY, edge * edge * 0.6f));
    }
  }
  t.drawCircle(120, 120, GLOBE_R + 1, LINE);
}
// A flat map centred on a point: radiusKm reaches the circle of radius 100.
static void flatMap(Adafruit_GFX &t, float lat0, float lon0, float radiusKm) {
  BandCanvas &band = static_cast<BandCanvas &>(t);
  const float perPx = radiusKm / FLAT_R / 111.0f, wide = perPx / max(0.2f, cosf(lat0 * PI / 180.0f));
  for (int y = 120 - FLAT_R; y <= 120 + FLAT_R; y++) {
    if (!band.has(y)) continue;
    const float lat = lat0 - (y - 120) * perPx;
    if (fabsf(lat) > 89) continue;
    const int half = (int)sqrtf((float)FLAT_R * FLAT_R - (float)(y - 120) * (y - 120));
    for (int x = 120 - half; x <= 120 + half; x++) {
      const float lon = lon0 + (x - 120) * wide;
      t.drawPixel(x, y, blend(SEA, LAND, (landSmooth(lat, lon) - 0.35f) * 3.3f));
    }
  }
  // Plate edges as a dotted line, from points about 60 km apart.
  const float reachLat = radiusKm / 111.0f, reachLon = reachLat / max(0.2f, cosf(lat0 * PI / 180.0f));
  for (int i = 0; i < PLATE_POINTS; i++) {
    const float a = (int16_t)pgm_read_word(&PLATE_POINT[i][0]) / 100.0f;
    if (fabsf(a - lat0) > reachLat) continue;
    float d = (int16_t)pgm_read_word(&PLATE_POINT[i][1]) / 100.0f - lon0;
    if (d > 180) d -= 360;
    if (d < -180) d += 360;
    if (fabsf(d) > reachLon) continue;
    const int x = 120 + lroundf(d / wide), y = 120 - lroundf((a - lat0) / perPx);
    if ((x - 120) * (x - 120) + (y - 120) * (y - 120) <= (FLAT_R - 1) * (FLAT_R - 1)) t.fillRect(x - 1, y - 1, 2, 2, HOT);
  }
}
static bool onFlat(float lat, float lon, float lat0, float lon0, float radiusKm, int &x, int &y) {
  const float perPx = radiusKm / FLAT_R / 111.0f, wide = perPx / max(0.2f, cosf(lat0 * PI / 180.0f));
  float d = lon - lon0;
  if (d > 180) d -= 360;
  if (d < -180) d += 360;
  x = 120 + lroundf(d / wide);
  y = 120 - lroundf((lat - lat0) / perPx);
  return (x - 120) * (x - 120) + (y - 120) * (y - 120) <= FLAT_R * FLAT_R;
}
static void home(Adafruit_GFX &t, int x, int y) {
  t.fillCircle(x, y, 5, SKY);
  t.drawCircle(x, y, 5, INK);
  t.fillCircle(x, y, 2, INK);
}

// ==== Big shared pieces ====
static void bigMag(Adafruit_GFX &t, float mag, int y, uint16_t color) {
  char b[8];
  snprintf(b, sizeof(b), "%.1f", mag);
  const int w = textWidth(t, b, fontBig(), 2);
  t.setFont(fontBig());
  t.setTextSize(2);
  t.setTextColor(color);
  t.setCursor(120 - w / 2 - 3, y);
  t.print(b);
  t.setTextSize(1);
  t.setFont(nullptr);
}
// Magnitude, place and time of one quake.
static void quakeCard(Adafruit_GFX &t, const Quake &q, const Frame &f, const char *title) {
  rim(t);
  center(t, title, 33, nullptr, MUTED);
  bigMag(t, q.mag, 108, magColor(q.mag));
  center(t, "MAGNITUDE", 126, nullptr, MUTED);
  char lead[28], ago[24];
  const char *name;
  splitPlace(q.place, lead, sizeof(lead), name);
  if (lead[0] && f.look.miles) {  // USGS gives this distance in kilometres
    const char *point = strstr(lead, "km ");
    if (point) {
      char miles[28];
      snprintf(miles, sizeof(miles), "%ld mi %s", lroundf(atoi(lead) * 0.621371f), point + 3);
      strlcpy(lead, miles, sizeof(lead));
    }
  }
  if (lead[0]) center(t, lead, 143, nullptr, INK);
  fitted(t, name, 166, 196, INK);
  agoText(ago, sizeof(ago), q.time, f.now);
  center(t, ago, 190, fontSmall(), ACCENT);
  if (q.tsunami) center(t, "see tsunami.gov", 206, nullptr, HOT);
}
static void quakeFacts(Adafruit_GFX &t, const Quake &q, const Frame &f, const char *title) {
  rim(t);
  center(t, title, 33, nullptr, MUTED);
  char a[24], b[48];
  distanceText(a, sizeof(a), kmBetween(f.lat, f.lon, q.lat, q.lon), f.look);
  headline(t, a, 82, INK);
  snprintf(b, sizeof(b), "%s of you", compassName(bearingTo(f.lat, f.lon, q.lat, q.lon)));
  center(t, b, 104, fontSmall(), ACCENT);
  t.drawFastHLine(50, 116, 140, LINE);
  distanceText(a, sizeof(a), q.depth, f.look);
  snprintf(b, sizeof(b), "%s deep", a);
  center(t, b, 143, fontMid(), INK);
  center(t, q.depth < 70 ? "shallow" : q.depth < 300 ? "intermediate" : "very deep", 161, nullptr, MUTED);
  clockText(a, sizeof(a), q.time, f.look);
  snprintf(b, sizeof(b), "at %s", a);
  center(t, b, 192, fontSmall(), INK);
}

#include "views_clocks.h"
#include "views_modules.h"

// ==== Setup and messages ====
static void message(Adafruit_GFX &t, const char *a, const char *b) {
  rim(t);
  center(t, a, 112, &FreeSansBold12pt7b, ACCENT);
  center(t, b, 144, &FreeSansBold12pt7b, INK);
}
static void drawSetup(Adafruit_GFX &t, const String &password) {
  rim(t);
  center(t, "SET UP", 48, &FreeSansBold12pt7b, ACCENT);
  center(t, "1. On your phone, join", 78, nullptr, MUTED);
  center(t, "RestlessEarth-Setup", 100, &FreeSansBold9pt7b, INK);
  center(t, "password", 120, nullptr, MUTED);
  center(t, password.c_str(), 144, &FreeSansBold12pt7b, ACCENT);
  center(t, "2. Then open", 170, nullptr, MUTED);
  center(t, "192.168.4.1", 192, &FreeSansBold9pt7b, INK);
}
