#pragma once
// Activity bars and the cutaway through the ground.

static void bars(Adafruit_GFX &t, const uint16_t *count, const float *largest, int n, int width, int gap, int floor_, int tall) {
  int most = 1;
  for (int i = 0; i < n; i++) most = max(most, (int)count[i]);
  const int left = 120 - (n * (width + gap) - gap) / 2;
  for (int i = 0; i < n; i++) {
    const int h = count[i] ? max(4, count[i] * tall / most) : 2;
    t.fillRoundRect(left + i * (width + gap), floor_ - h, width, h, h > 4 ? 2 : 0,
                    largest[i] >= 5.0f ? ACCENT : blend(SKY, INK, 0.5f));
  }
}
static void activityText(Adafruit_GFX &t, const Frame &f, const char *title, int total) {
  center(t, title, 33, nullptr, MUTED);
  char b[24];
  snprintf(b, sizeof(b), "%d", total);
  center(t, b, 78, fontBig(), INK);
  snprintf(b, sizeof(b), "M%.1f+ reported", f.minMag);
  center(t, b, 92, nullptr, MUTED);
}
static void drawActivity(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  activityText(t, f, "LAST 24 HOURS", f.world->day);
  bars(t, f.world->hours, f.world->hoursMax, 12, 9, 3, 171, 66);
  center(t, "2 hour steps", 186, nullptr, MUTED);
  center(t, "highlight: M5+", 200, nullptr, ACCENT);
}
static void weekActivity(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  activityText(t, f, "LAST 7 DAYS", f.world->week);
  bars(t, f.world->days, f.world->daysMax, 7, 15, 5, 171, 66);
  for (int i = 0; i < 7; i++) {
    const time_t when = f.now - (6 - i) * 86400L;
    struct tm local;
    localtime_r(&when, &local);
    const char letter[2] = {"SMTWTFS"[local.tm_wday], 0};
    center(t, letter, 184, nullptr, i == 6 ? INK : MUTED, 60 + i * 20);
  }
  center(t, "highlight: M5+", 200, nullptr, ACCENT);
}
// Fill one column of the ground, trimmed to the circle.
static void column(Adafruit_GFX &t, int x, int from, int to, uint16_t color) {
  const int low = 120 + (int)sqrtf(107.0f * 107 - (float)(x - 120) * (x - 120));
  if (min(to, low) > from) t.drawFastVLine(x, from, min(to, low) - from, color);
}
// Stretched near the top, so that shallow quakes do not all look alike.
static int sectionY(float km) { return 104 + (int)lroundf(sqrtf(constrain(km, 0.0f, 700.0f) / 700.0f) * 94); }
static void drawSection(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  const Quake &q = f.worldList[0];
  center(t, "FOCAL DEPTH", 33, nullptr, MUTED);
  char a[24];
  distanceText(a, sizeof(a), max(0.0f, q.depth), f.look);
  center(t, a, 64, fontMid(), INK);
  center(t, q.depth < 70 ? "shallow" : q.depth < 300 ? "intermediate" : "deep", 80, nullptr, ACCENT);
  const uint16_t grass = blend(LAND, INK, 0.2f), crust = blend(SKY, LAND, 0.75f);
  const uint16_t upper = blend(SKY, blend(LAND, HOT, 0.5f), 0.55f), lower = blend(SKY, HOT, 0.3f);
  for (int x = 14; x <= 226; x++) {
    const int top = 100 + lroundf(3.5f * sinf(x * 0.055f) + 2.0f * sinf(x * 0.13f));
    column(t, x, top, top + 6, grass);
    column(t, x, top + 6, sectionY(35), crust);
    column(t, x, sectionY(35), sectionY(410), upper);
    column(t, x, sectionY(410), 228, lower);
  }
  const int y = max(sectionY(q.depth), 112);
  for (int d = 102; d < y - 9; d += 7) t.fillRect(119, d, 2, 4, INK);
  t.drawCircle(120, y, 9 + (f.ms ? (f.ms / 250) % 5 : 0), INK);
  t.fillCircle(120, y, 5, HOT);
  t.drawCircle(120, y, 5, INK);
  center(t, "crust", sectionY(35) - 5, nullptr, INK, 62);
  center(t, "mantle", 166, nullptr, INK, 62);
  snprintf(a, sizeof(a), "M%.1f", q.mag);
  center(t, a, 213, nullptr, INK);
}
