#pragma once
// The weather screen and the days ahead.

static const char *skyWords(int code) {
  if (code == 0) return "Clear";
  if (code <= 2) return "Partly cloudy";
  if (code == 3) return "Cloudy";
  if (code <= 48) return "Fog";
  if (code <= 57) return "Drizzle";
  if (code <= 67) return "Rain";
  if (code <= 77) return "Snow";
  if (code <= 82) return "Showers";
  if (code <= 86) return "Snow showers";
  return "Thunderstorms";
}
static void cloud(Adafruit_GFX &t, int x, int y, int s, uint16_t color) {
  t.fillCircle(x - s / 2, y, s / 2, color);
  t.fillCircle(x, y - s / 3, s * 2 / 3, color);
  t.fillCircle(x + s * 2 / 3, y, s / 2, color);
  t.fillRect(x - s / 2, y, s * 7 / 6, s / 2 + 1, color);
}
// A small picture of the sky, about two and a half times "s" wide.
static void skyIcon(Adafruit_GFX &t, int x, int y, int s, int code, bool day) {
  const uint16_t grey = blend(SKY, INK, 0.6f), sun = rgb(255, 196, 40), wet = rgb(70, 150, 255);
  if (code <= 2) {
    const int cx = code ? x - s / 3 : x, cy = code ? y - s / 3 : y;
    if (day) {
      t.fillCircle(cx, cy, s * 2 / 3, sun);
      for (int i = 0; i < 8; i++) {
        const float a = i * PI / 4;
        t.drawLine(cx + lroundf(sinf(a) * s * 0.85f), cy - lroundf(cosf(a) * s * 0.85f),
                   cx + lroundf(sinf(a) * s * 1.15f), cy - lroundf(cosf(a) * s * 1.15f), sun);
      }
    } else {
      t.fillCircle(cx, cy, s * 3 / 4, rgb(236, 232, 200));
      t.fillCircle(cx + s / 3, cy - s / 4, s * 2 / 3, SKY);
    }
    if (code) cloud(t, x + s / 4, y + s / 4, s * 3 / 4, grey);
    return;
  }
  if (code == 45 || code == 48) {
    for (int i = -2; i <= 2; i++) t.fillRect(x - s + (i & 1) * s / 4, y + i * s / 3, s * 7 / 4, 2, grey);
    return;
  }
  cloud(t, x, y - s / 4, s, grey);
  if (code == 3) return;
  const bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  if (code >= 95) {
    t.fillTriangle(x + s / 6, y + s / 3, x - s / 3, y + s, x + s / 12, y + s * 3 / 4, sun);
    t.fillTriangle(x + s / 12, y + s * 3 / 4, x + s / 3, y + s * 2 / 3, x - s / 6, y + s * 4 / 3, sun);
    return;
  }
  for (int i = -1; i <= 1; i++) {
    const int px = x + i * s / 2, py = y + s * 3 / 4 + (i ? 0 : s / 6);
    if (snow) t.fillCircle(px, py, max(1, s / 9), INK);
    else t.drawLine(px, py - s / 6, px - s / 8, py + s / 5, wet);
  }
}
static int shownTemp(float celsius, const Look &look) { return lroundf(look.miles ? celsius * 1.8f + 32 : celsius); }
// A temperature with a drawn degree ring, centred on x.
static void temperature(Adafruit_GFX &t, int value, int x, int y, const GFXfont *font, int ring, uint16_t color) {
  char b[8];
  snprintf(b, sizeof(b), "%d", value);
  const int w = textWidth(t, b, font);
  center(t, b, y, font, color, x - ring);
  const int cx = x - ring + w / 2 + ring + 3, cy = y - ring * 5 + 4;
  t.drawCircle(cx, cy, ring, color);
  if (ring > 2) t.drawCircle(cx, cy, ring - 1, color);
}
static void noWeather(Adafruit_GFX &t) {
  center(t, "loading...", 124, fontSmall(), INK);
}
static void drawWeather(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "WEATHER NOW", 33, nullptr, MUTED);
  if (!f.weather || !f.weather->ready) { noWeather(t); return; }
  const Weather &w = *f.weather;
  skyIcon(t, 120, 66, 22, w.code, w.day);
  temperature(t, shownTemp(w.temp, f.look), 120, 135, fontBig(), 5, INK);
  center(t, skyWords(w.code), 163, fontSmall(), ACCENT);
  char b[32];
  snprintf(b, sizeof(b), "feels like %d", shownTemp(w.feels, f.look));
  center(t, b, 186, nullptr, MUTED);
  snprintf(b, sizeof(b), "high %d   low %d", shownTemp(w.days[0].high, f.look), shownTemp(w.days[0].low, f.look));
  center(t, b, 202, nullptr, INK);
}
static void weatherFacts(Adafruit_GFX &t, const Frame &f) {
  rim(t);
  center(t, "DAYS AHEAD", 33, nullptr, MUTED);
  if (!f.weather || !f.weather->ready) { noWeather(t); return; }
  const Weather &w = *f.weather;
  static const char *const NAMES[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  for (int i = 1; i < 4; i++) {
    const Weather::Day &d = w.days[i];
    const int y = 26 + i * 40;
    center(t, NAMES[d.weekday % 7], y + 6, fontSmall(), INK, 52);
    skyIcon(t, 100, y, 11, d.code, true);
    char b[24];
    snprintf(b, sizeof(b), "%d / %d", shownTemp(d.high, f.look), shownTemp(d.low, f.look));
    center(t, b, y + 3, fontSmall(), INK, 160);
    snprintf(b, sizeof(b), "rain %d%%", d.rain);
    center(t, b, y + 18, nullptr, MUTED, 160);
  }
  char b[40];
  snprintf(b, sizeof(b), "wind %ld %s %s", lroundf(f.look.miles ? w.wind * 0.621371f : w.wind), f.look.miles ? "mph" : "km/h", compassName(w.windFrom));
  center(t, b, 184, nullptr, ACCENT);
  snprintf(b, sizeof(b), "humidity %d%%", w.humidity);
  center(t, b, 200, nullptr, MUTED);
}
