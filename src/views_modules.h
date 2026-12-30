#pragma once
// The nine screens: a picture for the right, matching figures for the left.

static float globeMiddle(const Frame &f) {
  if (!f.ms) return f.lon;
  float m = f.lon + (f.ms % 72000UL) / 200.0f;  // one turn in 72 seconds
  return m > 180 ? m - 360 : m;
}
static void drawGlobe(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  const float middle = globeMiddle(f);
  globe(t, middle);
  int x, y;
  if (haveWorld(f))
    for (int i = f.world->count - 1; i >= 0; i--) {
      const Quake &q = f.worldList[i];
      if (f.now - (time_t)q.time < 86400 && onGlobe(q.lat, q.lon, middle, x, y)) quakeDot(t, x, y, q, f);
    }
  if (onGlobe(f.lat, f.lon, middle, x, y)) home(t, x, y);
  center(t, "24 HOURS", 28, nullptr, MUTED);
}
static void drawNearby(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  flatMap(t, f.lat, f.lon, f.nearKm);
  t.drawCircle(120, 120, FLAT_R / 2, blend(SEA, INK, 0.35f));
  t.drawCircle(120, 120, FLAT_R, blend(SEA, INK, 0.5f));
  int x, y;
  if (f.near)
    for (int i = f.near->count - 1; i >= 0; i--)
      if (onFlat(f.nearList[i].lat, f.nearList[i].lon, f.lat, f.lon, f.nearKm, x, y)) quakeDot(t, x, y, f.nearList[i], f);
  home(t, 120, 120);
  char a[24], b[32];
  distanceText(a, sizeof(a), f.nearKm, f.look);
  snprintf(b, sizeof(b), "within %s", a);
  center(t, b, 29, nullptr, INK);
  center(t, "past 30 days", 217, nullptr, MUTED);
}
static void nearbyFacts(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "NEAR YOU", 33, nullptr, MUTED);
  if (!f.near || !f.near->fetched) {
    center(t, "loading...", 124, fontSmall(), INK);
    center(t, f.nearNote, 150, nullptr, MUTED);
    return;
  }
  char a[32], b[40];
  snprintf(a, sizeof(a), "%d", f.near->week);
  center(t, a, 82, fontBig(), ACCENT);
  center(t, "quakes in 30 days", 100, nullptr, MUTED);
  if (!f.near->count) { center(t, "All quiet", 150, fontMid(), INK); return; }
  const Quake &n = f.nearList[0], &s = f.near->strongest;
  center(t, "LATEST", 122, nullptr, MUTED);
  agoText(a, sizeof(a), n.time, f.now);
  snprintf(b, sizeof(b), "M%.1f  %s", n.mag, a);
  center(t, b, 143, fontSmall(), INK);
  center(t, "STRONGEST", 164, nullptr, MUTED);
  distanceText(a, sizeof(a), kmBetween(f.lat, f.lon, s.lat, s.lon), f.look);
  snprintf(b, sizeof(b), "M%.1f  %s", s.mag, a);
  center(t, b, 186, fontSmall(), magColor(s.mag));
}
// A helicorder-style drum: six lines of four hours. Drawn from the quake list.
static void drawDrum(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "LAST 24 HOURS", 30, nullptr, MUTED);
  for (int line = 0; line < 6; line++) {
    const int y = 56 + line * 28;
    const BandCanvas &band = static_cast<BandCanvas &>(t);
    if (!band.has(y - 13) && !band.has(y) && !band.has(y + 13)) continue;
    const int half = (int)sqrtf(104.0f * 104 - (float)(y - 120) * (y - 120));
    const int x0 = 120 - half + 8, x1 = 120 + half - 8;
    const time_t start = f.now - (6 - line) * 4 * 3600L, span = 4 * 3600L;
    int last = y;
    for (int x = x0; x <= x1; x++) {
      const float when = (x - x0) / (float)(x1 - x0) * span;
      float v = sinf(x * 1.9f + line * 2.3f) * sinf(x * 0.71f) * 1.2f;  // background hum
      if (haveWorld(f))
        for (int i = 0; i < f.world->count; i++) {
          const Quake &q = f.worldList[i];
          const float after = when - (float)((long)q.time - (long)start);
          if (after < 0 || after > 2400 || q.mag < 4.0f) continue;
          const float size = min(13.0f, (q.mag - 3.5f) * 4.5f);
          v += size * expf(-after / 700.0f) * sinf(x * 2.4f);
        }
      const int yy = y + lroundf(constrain(v, -13.0f, 13.0f));
      if (x > x0) t.drawLine(x - 1, last, x, yy, line == 5 ? ACCENT : INK);
      last = yy;
    }
    if (line == 5) {
      const int pen = x1;
      t.fillCircle(pen, last, f.ms && (f.ms / 500) % 2 ? 2 : 3, HOT);
    }
  }
  center(t, "M4 and up", 220, nullptr, MUTED);
}
static void drumFacts(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "THE PAST DAY", 33, nullptr, MUTED);
  int n[3] = {0, 0, 0};
  for (int i = 0; i < f.world->count; i++) {
    const Quake &q = f.worldList[i];
    if (f.now - (time_t)q.time >= 86400) continue;
    if (q.mag >= 6) n[2]++;
    else if (q.mag >= 4.5f) n[1]++;
    else if (q.mag >= 4) n[0]++;
  }
  static const char *const NAMES[3] = {"M4.0 to 4.4", "M4.5 to 5.9", "M6 and up"};
  for (int i = 0; i < 3; i++) {
    char b[8];
    snprintf(b, sizeof(b), "%d", n[i]);
    center(t, b, 74 + i * 46, fontMid(), i == 2 ? HOT : i == 1 ? ACCENT : INK);
    center(t, NAMES[i], 89 + i * 46, nullptr, MUTED);
  }
  center(t, "trace is illustrative", 206, nullptr, MUTED);
}
// A 24-hour dial: midnight at the top, further out means stronger.
static void drawDay(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  for (int r = 36; r <= 84; r += 16) t.drawCircle(120, 120, r, LINE);
  static const char *const HOURS[4] = {"0", "6", "12", "18"};
  static const int16_t AT[4][2] = {{120, 29}, {213, 124}, {120, 218}, {27, 124}};
  for (int i = 0; i < 4; i++) center(t, HOURS[i], AT[i][1], nullptr, MUTED, AT[i][0]);
  struct tm local;
  localtime_r(&f.now, &local);
  const float hand = (local.tm_hour + local.tm_min / 60.0f) / 24.0f * 2 * PI;
  t.drawLine(120, 120, 120 + lroundf(sinf(hand) * 84), 120 - lroundf(cosf(hand) * 84), ACCENT);
  for (int i = f.world->count - 1; i >= 0; i--) {
    const Quake &q = f.worldList[i];
    if (f.now - (time_t)q.time >= 86400) continue;
    const time_t when = q.time;
    struct tm at;
    localtime_r(&when, &at);
    const float a = (at.tm_hour + at.tm_min / 60.0f) / 24.0f * 2 * PI;
    const float r = 14 + constrain(q.mag - 2.0f, 0.0f, 6.0f) * 11.5f;
    quakeDot(t, 120 + lroundf(sinf(a) * r), 120 - lroundf(cosf(a) * r), q, f);
  }
  t.fillCircle(120, 120, 3, INK);
}
static void dayFacts(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "WORLDWIDE", 33, nullptr, MUTED);
  char b[32];
  snprintf(b, sizeof(b), "%d", f.world->day);
  center(t, b, 96, fontBig(), ACCENT);
  snprintf(b, sizeof(b), "M%.1f+ today", f.minMag);
  center(t, b, 118, fontSmall(), INK);
  t.drawFastHLine(50, 134, 140, LINE);
  snprintf(b, sizeof(b), "%d", f.world->week);
  center(t, b, 168, fontMid(), INK);
  center(t, "in the past week", 186, nullptr, MUTED);
}
// Depth below the surface (square-root scale) against the past week.
static void drawDepth(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "DEPTH, PAST WEEK", 31, nullptr, MUTED);
  auto depthY = [](float km) { return 52 + (int)lroundf(sqrtf(constrain(km, 0.0f, 700.0f) / 700.0f) * 140); };
  t.drawFastHLine(52, 52, 136, ACCENT);
  static const int MARKS[] = {10, 70, 300, 700};
  for (int km : MARKS) {
    const int y = depthY(km);
    const int half = (int)sqrtf(100.0f * 100 - (float)(y - 120) * (y - 120));
    for (int x = 120 - half; x < 120 + half; x += 6) t.drawFastHLine(x, y, 2, LINE);
  }
  for (int i = f.world->count - 1; i >= 0; i--) {
    const Quake &q = f.worldList[i];
    const float age = (f.now - (time_t)q.time) / (7 * 86400.0f);
    if (age > 1) continue;
    const int y = depthY(q.depth);
    const int half = (int)sqrtf(83.0f * 83 - (float)(y - 120) * (y - 120));
    quakeDot(t, 120 + half - lroundf(age * 2 * half), y, q, f);
  }
  for (int km : MARKS) {  // labels last, so that dots never hide them
    char b[16];
    distanceText(b, sizeof(b), km, f.look);
    const int y = depthY(km), w = textWidth(t, b, nullptr);
    t.fillRect(120 - w / 2 - 3, y - 9, w + 6, 11, SKY);
    center(t, b, y - 1, nullptr, MUTED);
  }
  center(t, "older      newer", 208, nullptr, MUTED);
}
static void depthFacts(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "HOW DEEP", 33, nullptr, MUTED);
  int n[3] = {0, 0, 0};
  const Quake *deepest = &f.worldList[0];
  for (int i = 0; i < f.world->count; i++) {
    const Quake &q = f.worldList[i];
    n[q.depth < 70 ? 0 : q.depth < 300 ? 1 : 2]++;
    if (q.depth > deepest->depth) deepest = &q;
  }
  static const char *const NAMES[3] = {"shallow", "intermediate", "deep"};
  for (int i = 0; i < 3; i++) {
    char b[32];
    snprintf(b, sizeof(b), "%d %s", n[i], NAMES[i]);
    center(t, b, 72 + i * 28, fontSmall(), i ? INK : ACCENT);
  }
  t.drawFastHLine(50, 144, 140, LINE);
  center(t, "DEEPEST SHOWN", 164, nullptr, MUTED);
  char a[24];
  distanceText(a, sizeof(a), deepest->depth, f.look);
  center(t, a, 190, fontMid(), INK);
}
static void drawPlates(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  flatMap(t, f.lat, f.lon, 2500);
  home(t, 120, 120);
  center(t, "PLATE EDGES", 28, nullptr, HOT);
}
static void plateFacts(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "YOUR NEAREST", 46, nullptr, MUTED);
  center(t, "PLATE BOUNDARY", 60, nullptr, MUTED);
  char a[24], b[32];
  if (f.plateDistance < 0) { center(t, "working...", 124, fontSmall(), INK); return; }
  distanceText(a, sizeof(a), f.plateDistance, f.look);
  center(t, a, 124, fontBig(), ACCENT);
  snprintf(b, sizeof(b), "to the %s", compassName(f.plateBearing));
  center(t, b, 150, fontSmall(), INK);
  center(t, "Quakes can also strike", 184, nullptr, MUTED);
  center(t, "far from any boundary.", 196, nullptr, MUTED);
}
// Rough average speeds through the Earth, in km per second.
static constexpr float P_SPEED = 8.0f, S_SPEED = 4.5f;
static void drawWaves(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  const Quake &q = f.worldList[0];
  globe(t, q.lon);
  int x, y, hx, hy;
  const bool seen = onGlobe(q.lat, q.lon, q.lon, x, y);
  // The waves' journey replayed as two rings on the ground.
  const float far = kmBetween(q.lat, q.lon, f.lat, f.lon);
  const float travelled = f.ms ? (f.ms % 9000UL) / 9000.0f * 20000.0f : far;
  const float r = PI / 180.0f;
  auto ring = [&](float km, uint16_t color) {
    if (km <= 0 || km > 20000) return;
    const float d = km / 6371.0f, sl = sinf(q.lat * r), cl = cosf(q.lat * r), sd = sinf(d), cd = cosf(d);
    for (int a = 0; a < 360; a += 3) {
      const float la = asinf(sl * cd + cl * sd * cosf(a * r));
      const float lo = q.lon + atan2f(sinf(a * r) * sd * cl, cd - sl * sinf(la)) / r;
      int px, py;
      if (onGlobe(la / r, lo, q.lon, px, py)) t.fillRect(px - 1, py - 1, 2, 2, color);
    }
  };
  ring(travelled, INK);
  ring(travelled * S_SPEED / P_SPEED, HOT);
  if (seen) quakeDot(t, x, y, q, f);
  if (onGlobe(f.lat, f.lon, q.lon, hx, hy)) home(t, hx, hy);
  center(t, "WAVE REPLAY", 28, nullptr, MUTED);
}
static void waveFacts(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  const Quake &q = f.worldList[0];
  center(t, "FROM THE LATEST", 33, nullptr, MUTED);
  char a[32], b[48];
  snprintf(b, sizeof(b), "M%.1f", q.mag);
  center(t, b, 62, fontMid(), magColor(q.mag));
  distanceText(a, sizeof(a), kmBetween(f.lat, f.lon, q.lat, q.lon), f.look);
  snprintf(b, sizeof(b), "%s away", a);
  center(t, b, 82, nullptr, INK);
  const float far = kmBetween(f.lat, f.lon, q.lat, q.lon);
  const float speed[2] = {P_SPEED, S_SPEED};
  for (int i = 0; i < 2; i++) {
    const long sec = lroundf(far / speed[i]);
    center(t, i ? "slower S waves" : "first P waves", 108 + i * 46, nullptr, MUTED);
    snprintf(b, sizeof(b), "%ld m %02ld s", sec / 60, sec % 60);
    center(t, b, 132 + i * 46, fontMid(), i ? HOT : INK);
  }
  center(t, "rough travel times", 208, nullptr, MUTED);
}
#include "views_weather.h"
#include "views_more.h"
static const Quake *strongestQuake(const Frame &f) {
  return haveWorld(f) && f.world->strongest.time ? &f.world->strongest : nullptr;
}
static void drawRight(Adafruit_GFX &t, int view, const Frame &f) {
  if (f.alert) {
    quakeCard(t, f.alertQuake, f, "");
    const bool on = !f.ms || (f.ms / 400) % 2;
    t.fillRoundRect(68, 22, 104, 22, 11, on ? HOT : SKY);
    center(t, "NEW QUAKE", 38, fontSmall(), on ? SKY : HOT);
    return;
  }
  if (view == VIEW_GLOBE) drawGlobe(t, f);
  else if (view == VIEW_NEARBY) drawNearby(t, f);
  else if (view == VIEW_PLATES) drawPlates(t, f);
  else if (view == VIEW_WEATHER) drawWeather(t, f);
  else if (!haveWorld(f)) waiting(t, "LISTENING", f.note);
  else if (view == VIEW_DRUM) drawDrum(t, f);
  else if (view == VIEW_ACTIVITY) drawActivity(t, f);
  else if (view == VIEW_SECTION) drawSection(t, f);
  else if (view == VIEW_DAY) drawDay(t, f);
  else if (view == VIEW_DEPTH) drawDepth(t, f);
  else if (view == VIEW_WAVES) drawWaves(t, f);
  else if (view == VIEW_STRONGEST && strongestQuake(f)) quakeCard(t, *strongestQuake(f), f, "STRONGEST THIS WEEK");
  else quakeCard(t, f.worldList[0], f, "LATEST QUAKE");
}
static void drawLeft(Adafruit_GFX &t, int view, const Frame &f) {
  if (f.alert) quakeFacts(t, f.alertQuake, f, "WHERE");
  else if (view == VIEW_WEATHER) weatherFacts(t, f);
  else if (view == VIEW_GLOBE || !haveWorld(f)) {
    if (view == VIEW_NEARBY) nearbyFacts(t, f);
    else if (view == VIEW_PLATES) plateFacts(t, f);
    else drawClock(t, f);
  }
  else if (view == VIEW_NEARBY) nearbyFacts(t, f);
  else if (view == VIEW_PLATES) plateFacts(t, f);
  else if (view == VIEW_DRUM) drumFacts(t, f);
  else if (view == VIEW_ACTIVITY) weekActivity(t, f);
  else if (view == VIEW_SECTION) quakeCard(t, f.worldList[0], f, "LATEST QUAKE");
  else if (view == VIEW_DAY) dayFacts(t, f);
  else if (view == VIEW_DEPTH) depthFacts(t, f);
  else if (view == VIEW_WAVES) waveFacts(t, f);
  else if (view == VIEW_STRONGEST && strongestQuake(f)) quakeFacts(t, *strongestQuake(f), f, "STRONGEST");
  else quakeFacts(t, f.worldList[0], f, "LATEST QUAKE");
}
