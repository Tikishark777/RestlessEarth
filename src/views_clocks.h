#pragma once
// One clock face for each theme.

static void wiggle(Adafruit_GFX &t, int x0, int x1, int y, float height, uint32_t ms, uint16_t color) {
  int last = y;
  for (int x = x0; x <= x1; x++) {
    const float u = (x - x0) / (float)(x1 - x0), env = sinf(u * PI);
    const float p = x * 0.55f + ms / 160.0f;
    const int now_ = y + lroundf(height * env * env * sinf(p) * (0.6f + 0.4f * sinf(p * 0.37f)));
    if (x > x0) t.drawLine(x - 1, last, x, now_, color);
    last = now_;
  }
}
// Rolling ground, trimmed to the circle.
static void hill(Adafruit_GFX &t, int top, float height, float phase, uint16_t color) {
  for (int x = 14; x <= 226; x++) {
    const int y = top + lroundf(height * sinf(x * 0.035f + phase));
    const int low = 120 + (int)sqrtf(107.0f * 107 - (float)(x - 120) * (x - 120));
    if (low > y) t.drawFastVLine(x, y, low - y, color);
  }
}
// The Living Sky scene behind the clock: sun or moon, ground, a tree and the weather.
static void skyScene(Adafruit_GFX &t, const Frame &f) {
  static const uint16_t GROUND[4][2] = {{rgb(84, 148, 70), rgb(50, 108, 52)}, {rgb(72, 138, 56), rgb(42, 100, 44)},
                                        {rgb(166, 98, 38), rgb(112, 64, 28)}, {rgb(206, 220, 234), rgb(160, 180, 204)}};
  if (NIGHT) {
    for (int i = 0; i < 34; i++) {
      const int x = 34 + (i * 67) % 173, y = 34 + (i * 41) % 112;
      if (hypotf(x - 120, y - 120) > 104) continue;
      const bool bright = f.ms && (f.ms / 700 + i) % 7 == 0;
      t.fillRect(x, y, bright ? 2 : 1, bright ? 2 : 1, bright ? INK : MUTED);
    }
    t.fillCircle(120, 40, 11, rgb(240, 238, 214));
    t.fillCircle(126, 36, 10, SKY);
  } else {
    const uint16_t sun = SEASON == WINTER ? rgb(255, 240, 200) : rgb(255, 214, 60);
    for (int i = 0; i < 10; i++) {
      const float a = i * PI / 5 + (f.ms % 20000UL) * 2 * PI / 20000.0f;
      t.drawLine(120 + lroundf(sinf(a) * 13), 40 - lroundf(cosf(a) * 13), 120 + lroundf(sinf(a) * 18), 40 - lroundf(cosf(a) * 18), sun);
    }
    t.fillCircle(120, 40, 10, sun);
  }
  const float dim = NIGHT ? 0.6f : 0.0f;
  hill(t, 168, 7, 1.2f, blend(GROUND[SEASON][0], SKY, dim));
  hill(t, 190, 5, 4.0f, blend(GROUND[SEASON][1], SKY, dim));
  const uint16_t wood = blend(rgb(92, 60, 36), SKY, dim * 0.6f);
  t.fillRect(59, 158, 5, 24, wood);
  if (SEASON == WINTER) {  // bare branches and a fir
    for (int k = 0; k < 2; k++) {
      t.drawLine(61 + k, 166, 48 + k, 153, wood); t.drawLine(61 + k, 162, 74 + k, 149, wood); t.drawLine(61 + k, 158, 56 + k, 142, wood);
    }
    const uint16_t fir = blend(rgb(36, 96, 70), SKY, dim);
    for (int k = 0; k < 3; k++) t.fillTriangle(178, 148 + k * 9, 166 - k * 3, 164 + k * 9, 190 + k * 3, 164 + k * 9, fir);
  } else {
    const uint16_t leaf = blend(SEASON == SPRING ? rgb(246, 160, 198) : SEASON == SUMMER ? rgb(40, 130, 50) : rgb(214, 100, 28), SKY, dim);
    t.fillCircle(61, 153, 14, leaf); t.fillCircle(50, 161, 10, leaf); t.fillCircle(72, 161, 10, leaf);
  }
}
// Falling flakes, petals and leaves; fireflies on summer nights.
static void skyWeather(Adafruit_GFX &t, const Frame &f) {
  if (SEASON == SUMMER) {
    if (!NIGHT) return;
    for (int i = 0; i < 9; i++) {
      const float p = f.ms / 1400.0f + i * 2.1f;
      const int x = 52 + (i * 47) % 140 + lroundf(6 * sinf(p)), y = 158 + (i * 13) % 34 + lroundf(4 * cosf(p * 1.3f));
      if (!f.ms || sinf(p * 1.7f) > -0.3f) t.fillCircle(x, y, 1, rgb(230, 255, 110));
    }
    return;
  }
  for (int i = 0; i < 10; i++) {
    const int y = 44 + (int)((i * 53 + f.ms / (SEASON == WINTER ? 90 : 70)) % 148);
    const int x = 40 + (i * 61) % 160 + lroundf(5 * sinf(y * 0.08f + i));
    if (hypotf(x - 120, y - 120) > 100) continue;
    if (SEASON == WINTER) t.fillCircle(x, y, 1 + i % 2, rgb(240, 248, 255));
    else if (SEASON == SPRING) t.fillCircle(x, y, 2, rgb(255, 188, 214));
    else motif(t, x, y, AUTUMN, 3);
  }
}
static void drawClock(Adafruit_GFX &t, const Frame &f) {
  struct tm local;
  localtime_r(&f.now, &local);
  char time_[12], date[24], line[40];
  clockText(time_, sizeof(time_), f.now, f.look, false);
  strftime(date, sizeof(date), "%a %b %d", &local);
  const char *half = f.look.clock24 ? "" : local.tm_hour < 12 ? "AM" : "PM";
  rim(t);
  if (THEME == THEME_MINIMAL) {
    for (int i = 0; i < 12; i++) {
      const float a = i * PI / 6;
      t.drawLine(120 + lroundf(sinf(a) * 96), 120 - lroundf(cosf(a) * 96), 120 + lroundf(sinf(a) * 105), 120 - lroundf(cosf(a) * 105), MUTED);
    }
    auto hand = [&](float turns, int length, int width, uint16_t color) {
      const float a = turns * 2 * PI, s = sinf(a), c = cosf(a);
      for (int k = -width; k <= width; k++)
        t.drawLine(120 + lroundf(c * k), 120 + lroundf(s * k), 120 + lroundf(s * length + c * k), 120 - lroundf(c * length - s * k), color);
    };
    center(t, date, 164, &FreeSans9pt7b, MUTED);
    hand((local.tm_hour % 12 + local.tm_min / 60.0f) / 12.0f, 56, 2, INK);
    hand((local.tm_min + local.tm_sec / 60.0f) / 60.0f, 92, 1, INK);
    hand(local.tm_sec / 60.0f, 100, 0, HOT);
    t.fillCircle(120, 120, 4, HOT);
  } else {
    if (THEME == THEME_MAGMA) {  // a volcano with a glowing throat
      for (int r = 30; r >= 6; r -= 6) t.fillCircle(120, 160, r, blend(SKY, ACCENT, (36 - r) / 40.0f));
      t.fillTriangle(62, 196, 120, 150, 178, 196, rgb(52, 20, 14));
      t.fillTriangle(108, 160, 120, 150, 132, 160, rgb(255, 196, 60));
      t.drawLine(116, 160, 106, 180, ACCENT);
      t.drawLine(125, 160, 134, 188, ACCENT);
      for (int i = 0; i < 7; i++) t.fillCircle(120 + ((i * 37) % 25) - 12, 148 - (int)((f.ms / 90 + i * 9) % 18), 1, rgb(255, 224, 90));
    }
    if (THEME == THEME_OCEAN)
      for (int k = 0; k < 3; k++) wiggle(t, 36 - k * 2, 204 + k * 2, 164 + k * 10, 3 + k, f.ms + k * 700, blend(ACCENT, SKY, 0.2f * k));
    if (THEME == THEME_CONTROL)
      for (int k = 40; k <= 200; k += 40) {
        t.drawFastVLine(k, 56, 128, blend(SKY, LINE, 0.6f));
        if (k >= 80 && k <= 160) t.drawFastHLine(30, k, 180, blend(SKY, LINE, 0.6f));
      }
    if (THEME == THEME_SKY) { skyScene(t, f); skyWeather(t, f); }
    if (THEME == THEME_PAPER)
      for (int y = 64; y <= 184; y += 12) t.drawFastHLine(38, y, 164, LINE);
    center(t, date, 70, fontSmall(), THEME == THEME_PAPER ? INK : MUTED);
    const int w = textWidth(t, time_, fontBig());
    center(t, time_, 126, fontBig(), THEME == THEME_CONTROL ? ACCENT : INK);
    if (half[0]) center(t, half, 144, nullptr, ACCENT, 120 + w / 2 - 6);
    // Seconds: a dot circling the rim.
    const float a = local.tm_sec / 60.0f * 2 * PI;
    t.fillCircle(120 + lroundf(sinf(a) * 103), 120 - lroundf(cosf(a) * 103), 4, THEME == THEME_PAPER ? HOT : ACCENT);
    if (THEME == THEME_STATION || THEME == THEME_PAPER) wiggle(t, 36, 204, 172, 14, f.ms, THEME == THEME_PAPER ? HOT : ACCENT);
  }
  if (f.address[0]) center(t, f.address, 206, nullptr, ACCENT);
  else if (THEME != THEME_MINIMAL && haveWorld(f)) {
    snprintf(line, sizeof(line), "%d quakes today", f.world->day);
    center(t, line, 208, nullptr, THEME == THEME_SKY ? (!NIGHT && SEASON == WINTER ? rgb(0, 0, 0) : INK) : MUTED);
  }
}
