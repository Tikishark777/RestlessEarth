/*
 * Restless Earth v0.11.0 - a live earthquake clock on two round screens.
 * John Christensen (@Tikishark777). MIT License.
 * Pin layout follows GulfCoastMaker's SkyOrb.
 * Data: USGS Earthquake Hazards Program, Open-Meteo (time zone), OpenStreetMap place search.
 * For interest only. This is not an earthquake or tsunami warning system.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <SPI.h>
#include <Adafruit_GC9A01A.h>
#include <ArduinoJson.h>
#include <time.h>
#include "band_canvas.h"
#include "views.h"
#include "web_ui.h"

static const char VERSION[] = "0.11.0";
static const char AGENT[] = "RestlessEarth/0.11.0 (+https://github.com/Tikishark777/RestlessEarth)";

struct Settings {
  String site = "Seattle, WA", ssid, password;
  double lat = 47.6062, lon = -122.3321;
  int view = VIEW_ROTATE, rotation = ALL_VIEWS, rotateSeconds = 20;
  int theme = THEME_STATION, leftMode = 0, scheme = 0;
  int units = 0;    // 0 miles, 1 kilometres
  int nearKm = 500, minMag = 0;  // world list: 0 is M2.5+, 1 is M4.5+
  bool alertOn = true;
  int alertMag = 3, alertKm = 300;
  bool clock24 = false, motion = true;
  bool nightOn = false;
  int nightStart = 22 * 60, nightEnd = 7 * 60, nightLevel = 0;
};

static Adafruit_GC9A01A rightTft(5, 2, 4);     // CS, DC, RES
static Adafruit_GC9A01A leftTft(16, 17, 21);
static WebServer server(80);
static DNSServer dns;
static Preferences prefs;
static SemaphoreHandle_t guard;        // settings and time zone
static SemaphoreHandle_t dataGuard;    // the quake lists
static SemaphoreHandle_t downloading;  // one secure connection at a time

static Settings settings;          // changed only by the main loop, under guard
static Feed worldFeed, nearFeed;   // changed by the network task, under dataGuard
static Quake worldList[WORLD_MAX], nearList[NEAR_MAX];  // the same
static String zoneName = "";
static int zoneOffset = 0;
static String apPassword, pagePassword;
static volatile bool fetchWanted = true, zoneChanged = false, redraw = true;
static bool apMode = false;
static uint32_t connectedAt = 0;

static Settings snapshot() {
  xSemaphoreTake(guard, portMAX_DELAY);
  Settings s = settings;
  xSemaphoreGive(guard);
  return s;
}

// ==== Drawing ====
static BandCanvas band;
static int brightness = 100, colourScheme = 0;
static int tiltLeft = 0, tiltRight = 0;
static constexpr int TILT_MAX = 10, TILT_STRIP = 24, TILT_WINDOW = 3 * TILT_STRIP;
static uint16_t *tiltBuffer = nullptr;  // only claimed if a screen is tilted
static bool tiltReady() {
  if (!tiltBuffer) tiltBuffer = (uint16_t *)malloc(TILT_WINDOW * BandCanvas::SIZE * 2);
  return tiltBuffer != nullptr;
}
static inline void dimPixels(uint16_t *px, int count) {
  if (brightness >= 100) return;
  for (int i = 0; i < count; i++) {
    const uint16_t c = px[i];
    px[i] = (((c >> 11) * brightness / 100) << 11) | ((((c >> 5) & 63) * brightness / 100) << 5) | ((c & 31) * brightness / 100);
  }
}
static inline uint32_t spread(uint16_t c) { return (c | ((uint32_t)c << 16)) & 0x07E0F81F; }
static inline uint32_t mix(uint32_t a, uint32_t b, uint32_t f) { return ((a * (32 - f) + b * f) >> 5) & 0x07E0F81F; }
static inline void finishPixels(uint16_t *px, int count) {
  tint(px, count, colourScheme);
  dimPixels(px, count);
}
// Strip-by-strip drawing turned about the centre of the screen. The last three
// strips are kept so that each finished row can be sampled from them.
template <typename Draw>
static void presentTilted(Adafruit_GC9A01A &tft, Draw draw, int degrees) {
  const int SIZE = BandCanvas::SIZE, ROWS = BandCanvas::ROWS;
  const float angle = degrees * PI / 180.0f, co = cosf(angle), si = sinf(angle);
  const int32_t stepX = lroundf(co * 65536), stepY = lroundf(-si * 65536);
  uint16_t *out = band.pixels();
  int row = 0;
  for (int top = 0; top < SIZE; top += TILT_STRIP) {
    band.startBand(top, tiltBuffer + (top % TILT_WINDOW) * SIZE, TILT_STRIP);
    draw(band);
    const int ready = top + TILT_STRIP - 1;
    for (; row < SIZE; row++) {
      const float dy = row - 119.5f;
      if (min((int)floorf(co * dy + fabsf(si) * 119.5f + 119.5f) + 1, SIZE - 1) > ready) break;
      int32_t x = lroundf((-co * 119.5f + si * dy + 119.5f) * 65536);
      int32_t y = lroundf((si * 119.5f + co * dy + 119.5f) * 65536);
      uint16_t *line = out + (row % ROWS) * SIZE;
      for (int col = 0; col < SIZE; col++, x += stepX, y += stepY) {
        const int ix = x >> 16, iy = y >> 16;
        auto at = [&](int px, int py) -> uint32_t {
          if (px < 0 || px >= SIZE || py < 0 || py >= SIZE) return 0;
          return spread(tiltBuffer[(py % TILT_WINDOW) * SIZE + px]);
        };
        const uint32_t fx = (x >> 11) & 31, fy = (y >> 11) & 31;
        const uint32_t v = mix(mix(at(ix, iy), at(ix + 1, iy), fx), mix(at(ix, iy + 1), at(ix + 1, iy + 1), fx), fy);
        line[col] = (uint16_t)(v | (v >> 16));
      }
      if (row % ROWS == ROWS - 1) {
        finishPixels(out, SIZE * ROWS);
        tft.drawRGBBitmap(0, row - ROWS + 1, out, SIZE, ROWS);
      }
    }
  }
}
template <typename Draw>
static void present(Adafruit_GC9A01A &tft, Draw draw) {
  const int tilt = &tft == &leftTft ? tiltLeft : tiltRight;
  if (tilt && tiltReady()) { presentTilted(tft, draw, tilt); return; }
  for (int16_t top = 0; top < BandCanvas::SIZE; top += BandCanvas::ROWS) {
    band.startBand(top);
    draw(band);
    finishPixels(band.pixels(), BandCanvas::SIZE * BandCanvas::ROWS);
    tft.drawRGBBitmap(0, top, band.pixels(), BandCanvas::SIZE, BandCanvas::ROWS);
  }
}

// ==== Time zones ====
// Full daylight-saving rules for common zones, so that pass times later in the
// week stay right across a clock change. Others use the current offset.
struct Rule { const char *zone, *posix; };
static const Rule RULES[] = {
    {"America/Los_Angeles", "PST8PDT,M3.2.0,M11.1.0"}, {"America/Vancouver", "PST8PDT,M3.2.0,M11.1.0"},
    {"America/Denver", "MST7MDT,M3.2.0,M11.1.0"}, {"America/Phoenix", "MST7"},
    {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0"}, {"America/New_York", "EST5EDT,M3.2.0,M11.1.0"},
    {"America/Detroit", "EST5EDT,M3.2.0,M11.1.0"}, {"America/Toronto", "EST5EDT,M3.2.0,M11.1.0"},
    {"America/Halifax", "AST4ADT,M3.2.0,M11.1.0"}, {"America/St_Johns", "NST3:30NDT,M3.2.0,M11.1.0"},
    {"America/Anchorage", "AKST9AKDT,M3.2.0,M11.1.0"}, {"America/Juneau", "AKST9AKDT,M3.2.0,M11.1.0"},
    {"Pacific/Honolulu", "HST10"}, {"America/Puerto_Rico", "AST4"}, {"Pacific/Guam", "ChST-10"},
    {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0"}, {"Europe/Dublin", "GMT0IST,M3.5.0/1,M10.5.0"},
    {"Europe/Lisbon", "WET0WEST,M3.5.0/1,M10.5.0"}, {"Europe/Paris", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Berlin", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"Europe/Madrid", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Rome", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"Europe/Amsterdam", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Stockholm", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"Europe/Oslo", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Copenhagen", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"Europe/Athens", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Helsinki", "EET-2EEST,M3.5.0/3,M10.5.0/4"}, {"Asia/Tokyo", "JST-9"},
    {"Asia/Kolkata", "IST-5:30"}, {"Australia/Sydney", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"Australia/Melbourne", "AEST-10AEDT,M10.1.0,M4.1.0/3"}, {"Australia/Brisbane", "AEST-10"},
    {"Australia/Perth", "AWST-8"}, {"Pacific/Auckland", "NZST-12NZDT,M9.5.0,M4.1.0/3"}};
static bool knownZone = false;
static String shownZone;  // main loop's copy of zoneName
static void applyZone() {
  xSemaphoreTake(guard, portMAX_DELAY);
  const String name = zoneName;
  const int offset = zoneOffset;
  xSemaphoreGive(guard);
  shownZone = name;
  String rule;
  for (const Rule &r : RULES)
    if (name == r.zone) rule = r.posix;
  knownZone = rule.length() > 0;
  if (!knownZone) {  // POSIX offsets count the other way round
    char b[24];
    const int a = abs(offset);
    snprintf(b, sizeof(b), "LCL%c%d:%02d", offset >= 0 ? '-' : '+', a / 3600, (a % 3600) / 60);
    rule = b;
  }
  setenv("TZ", rule.c_str(), 1);
  tzset();
}
// ==== Saved settings ====
static void savePrefs() {
  const Settings s = snapshot();
  prefs.putString("site", s.site); prefs.putString("ssid", s.ssid); prefs.putString("password", s.password);
  prefs.putDouble("lat", s.lat); prefs.putDouble("lon", s.lon);
  prefs.putInt("view", s.view); prefs.putInt("rotation", s.rotation); prefs.putInt("period", s.rotateSeconds);
  prefs.putInt("theme", s.theme); prefs.putInt("left", s.leftMode); prefs.putInt("scheme", s.scheme);
  prefs.putInt("units", s.units); prefs.putInt("near", s.nearKm); prefs.putInt("minmag", s.minMag);
  prefs.putBool("alert", s.alertOn); prefs.putInt("amag", s.alertMag); prefs.putInt("akm", s.alertKm);
  prefs.putBool("clock24", s.clock24); prefs.putBool("motion", s.motion);
  prefs.putBool("night", s.nightOn); prefs.putInt("nstart", s.nightStart); prefs.putInt("nend", s.nightEnd);
  prefs.putInt("nlevel", s.nightLevel); prefs.putInt("tiltl", tiltLeft); prefs.putInt("tiltr", tiltRight);
}
static int nearChoice(int km) { return km == 300 || km == 1000 || km == 2000 ? km : 500; }
static void loadPrefs() {
  prefs.begin("restless", false);
  Settings &s = settings;
  s.site = prefs.getString("site", s.site); s.ssid = prefs.getString("ssid", ""); s.password = prefs.getString("password", "");
  s.lat = prefs.getDouble("lat", s.lat); s.lon = prefs.getDouble("lon", s.lon);
  s.view = constrain(prefs.getInt("view", s.view), 0, VIEW_END - 1);
  s.rotation = prefs.getInt("rotation", s.rotation) & ALL_VIEWS;
  if (!prefs.isKey("weather")) {  // join the new screen to a rotation saved before it existed
    s.rotation |= 1 << VIEW_WEATHER;
    prefs.putBool("weather", true);
  }
  if (!prefs.isKey("cutaway")) {
    s.rotation |= (1 << VIEW_ACTIVITY) | (1 << VIEW_SECTION);
    prefs.putBool("cutaway", true);
  }
  s.rotateSeconds = constrain(prefs.getInt("period", 20), 10, 60);
  s.theme = constrain(prefs.getInt("theme", 0), 0, THEME_COUNT - 1);
  s.leftMode = constrain(prefs.getInt("left", 0), 0, 1); s.scheme = constrain(prefs.getInt("scheme", 0), 0, 2);
  s.units = constrain(prefs.getInt("units", 0), 0, 1); s.nearKm = nearChoice(prefs.getInt("near", 500));
  s.minMag = constrain(prefs.getInt("minmag", 0), 0, 1);
  s.alertOn = prefs.getBool("alert", true); s.alertMag = constrain(prefs.getInt("amag", 3), 2, 6);
  s.alertKm = constrain(prefs.getInt("akm", 300), 50, 1000);
  s.clock24 = prefs.getBool("clock24", false); s.motion = prefs.getBool("motion", true);
  s.nightOn = prefs.getBool("night", false); s.nightStart = prefs.getInt("nstart", 22 * 60);
  s.nightEnd = prefs.getInt("nend", 7 * 60); s.nightLevel = constrain(prefs.getInt("nlevel", 0), 0, 2);
  tiltLeft = constrain(prefs.getInt("tiltl", 0), -TILT_MAX, TILT_MAX);
  tiltRight = constrain(prefs.getInt("tiltr", 0), -TILT_MAX, TILT_MAX);
  zoneName = prefs.getString("zone", ""); zoneOffset = prefs.getInt("zoneoff", 0);
  apPassword = prefs.getString("appass", ""); pagePassword = prefs.getString("webpass", "");
}

// ==== Downloads (network task only) ====
// While someone is using the settings page, the earthquake downloads wait.
static volatile uint32_t pageUsedAt = 0;
static void pageUsed() { pageUsedAt = millis() | 1; }
static bool pageBusy() { return pageUsedAt && millis() - pageUsedAt < 30000UL; }
// Reads a download while letting the rest of the chip run, and gives up if the
// connection closes, goes silent, takes too long or the settings page needs it.
struct Patient {
  WiFiClientSecure &c;
  uint32_t began = millis(), taken = 0;
  int held = -1;
  explicit Patient(WiFiClientSecure &client) : c(client) {}
  bool chunked = false;  // some servers send the list in numbered pieces
  long left = 0;
  int next() {
    if (!chunked) return raw();
    while (left == 0) {
      int x = raw(), digits = 0;
      while (x == '\r' || x == '\n') x = raw();
      for (; x >= 0 && isxdigit(x); x = raw(), digits++) left = left * 16 + (isdigit(x) ? x - '0' : (x | 32) - 'a' + 10);
      while (x >= 0 && x != '\n') x = raw();
      if (x < 0 || !digits || !left) return -1;
    }
    left--;
    return raw();
  }
  int raw() {
    for (const uint32_t since = millis();;) {
      if (pageBusy() || millis() - began > 60000UL) return -1;
      if (c.available() > 0) {
        if (!(++taken & 511)) delay(1);
        return c.read();
      }
      if (!c.connected() || millis() - since > 10000UL) return -1;
      delay(2);
    }
  }
  int peek() { if (held < 0) held = next(); return held; }
  int read() { const int x = peek(); held = -1; return x; }
  size_t readBytes(char *out, size_t n) {
    size_t k = 0;
    while (k < n) {
      const int x = read();
      if (x < 0) break;
      out[k++] = x;
    }
    return k;
  }
  bool find(const char *word) {
    size_t i = 0;
    while (word[i]) {
      const int x = read();
      if (x < 0) return false;
      i = x == word[i] ? i + 1 : x == word[0] ? 1 : 0;
    }
    return true;
  }
};
static Weather weatherNow;
struct Turn {
  Turn() { xSemaphoreTake(downloading, portMAX_DELAY); }
  ~Turn() { xSemaphoreGive(downloading); }
};
static bool getJson(const String &url, JsonDocument &doc, JsonDocument *filter = nullptr) {
  if (WiFi.status() != WL_CONNECTED) return false;
  Turn turn;
  WiFiClientSecure client;
  client.setInsecure();  // public read-only data; the server is not verified
  client.setTimeout(12);
  HTTPClient http;
  http.setTimeout(12000);
  http.useHTTP10(true);  // lets the JSON be read straight from the connection
  if (!http.begin(client, url)) return false;
  http.setUserAgent(AGENT);
  const int code = http.GET();
  bool ok = false;
  if (code == 200)
    ok = !(filter ? deserializeJson(doc, http.getStream(), DeserializationOption::Filter(*filter))
                  : deserializeJson(doc, http.getStream()));
  http.end();
  Serial.printf("[HTTP] %d %s\n", code, ok ? "ok" : url.c_str());
  return ok;
}
// The next character that is not white space, or -1 if the download stalls.
static int nextChar(Patient &in) {
  char c;
  do {
    if (in.readBytes(&c, 1) != 1) return -1;
  } while (isspace((uint8_t)c));
  return c;
}
static Quake staging[WORLD_MAX];
// What happened to the last worldwide download, shown while there is nothing else to show.
static char worldNote[40] = "first download on its way";
static char nearNote[40] = "first download on its way";
// Reads a USGS list one quake at a time, so that memory use stays small.
static bool fetchFeed(const String &url, Feed &feed, int room, char *note = nullptr) {
  if (WiFi.status() != WL_CONNECTED) return false;
  Turn turn;
  WiFiClientSecure client;
  client.setInsecure();  // public read-only data; the server is not verified
  client.setTimeout(12);
  HTTPClient http;
  http.setTimeout(12000);
  http.useHTTP10(true);
  if (!http.begin(client, url)) return false;
  http.setUserAgent(AGENT);
  // Without this the list may arrive compressed, which cannot be read here.
  http.addHeader("Accept-Encoding", "identity");
  static const char *WANTED[] = {"Content-Encoding", "Transfer-Encoding"};
  http.collectHeaders(WANTED, 2);
  const int code = http.GET();
  bool complete = false;
  feed = Feed();
  if (code == 200) {
    Patient in(client);
    in.chunked = http.header("Transfer-Encoding").indexOf("chunked") >= 0;
    JsonDocument filter, doc;
    filter["properties"]["mag"] = true;
    filter["properties"]["place"] = true;
    filter["properties"]["time"] = true;
    filter["properties"]["tsunami"] = true;
    filter["geometry"]["coordinates"] = true;
    const time_t now = time(nullptr);
    if (in.find("\"features\":") && nextChar(in) == '[') {
      for (;;) {
        // An empty list closes at once.
        if (in.peek() == ']') { complete = true; break; }
        if (deserializeJson(doc, in, DeserializationOption::Filter(filter))) break;
        JsonObject p = doc["properties"];
        JsonArray c = doc["geometry"]["coordinates"];
        if (!p["mag"].isNull() && c.size() >= 2) {
          Quake q;
          q.mag = p["mag"].as<float>();
          q.time = (uint32_t)(p["time"].as<long long>() / 1000);
          q.tsunami = (p["tsunami"] | 0) == 1;
          q.lon = c[0].as<float>(); q.lat = c[1].as<float>(); q.depth = c[2] | 0.0f;
          strlcpy(q.place, p["place"] | "Unnamed location", sizeof(q.place));
          feed.week++;
          if (now - (time_t)q.time < 86400) feed.day++;
          const long age = max(0L, (long)(now - (time_t)q.time));
          if (age < 86400L) {
            const int i = 11 - age / 7200;
            feed.hours[i]++; feed.hoursMax[i] = max(feed.hoursMax[i], q.mag);
          }
          if (age < 7 * 86400L) {
            const int i = 6 - age / 86400;
            feed.days[i]++; feed.daysMax[i] = max(feed.daysMax[i], q.mag);
          }
          if (feed.strongest.time == 0 || q.mag > feed.strongest.mag) feed.strongest = q;
          if (feed.count < room) staging[feed.count++] = q;  // newest come first
        }
        const int sep = nextChar(in);
        if (sep == ']') { complete = true; break; }
        if (sep != ',') break;
      }
    }
  }
  const bool squeezed = http.header("Content-Encoding").indexOf("zip") >= 0;
  http.end();
  if (note && !complete) {
    if (code < 0) snprintf(note, sizeof(worldNote), "no connection (%d)", code);
    else if (code != 200) snprintf(note, sizeof(worldNote), "USGS answered %d", code);
    else if (squeezed) snprintf(note, sizeof(worldNote), "list came compressed");
    else snprintf(note, sizeof(worldNote), "list cut off after %d", feed.week);
  }
  Serial.printf("[USGS] %d %s, %d quakes\n", code, complete ? "ok" : "failed", feed.week);
  if (complete) feed.fetched = time(nullptr);
  return complete;
}
static void publish(const Feed &feed, Feed &live, Quake *list) {
  xSemaphoreTake(dataGuard, portMAX_DELAY);
  live = feed;
  memcpy(list, staging, feed.count * sizeof(Quake));
  xSemaphoreGive(dataGuard);
  redraw = true;
}
static bool fetchWorld() {
  const Settings s = snapshot();
  Feed feed;
  if (!fetchFeed(String("https://earthquake.usgs.gov/earthquakes/feed/v1.0/summary/") + (s.minMag ? "4.5" : "2.5") + "_week.geojson",
                 feed, WORLD_MAX, worldNote))
    return false;
  if (s.minMag == snapshot().minMag) publish(feed, worldFeed, worldList);
  return true;
}
static bool fetchNear() {
  const Settings s = snapshot();
  const time_t from = time(nullptr) - 30L * 86400;
  struct tm t;
  gmtime_r(&from, &t);
  char day[16];
  strftime(day, sizeof(day), "%Y-%m-%d", &t);
  const String url = "https://earthquake.usgs.gov/fdsnws/event/1/query?format=geojson&orderby=time&limit=300&minmagnitude=1"
                     "&latitude=" + String(s.lat, 4) + "&longitude=" + String(s.lon, 4) +
                     "&maxradiuskm=" + String(s.nearKm) + "&starttime=" + day;
  Feed feed;
  if (!fetchFeed(url, feed, NEAR_MAX, nearNote)) return false;
  const Settings after = snapshot();
  if (s.lat == after.lat && s.lon == after.lon && s.nearKm == after.nearKm) publish(feed, nearFeed, nearList);
  return true;
}
// The weather, which also tells the clock its time zone.
static bool fetchZone() {
  const Settings s = snapshot();
  JsonDocument doc;
  if (!getJson("https://api.open-meteo.com/v1/forecast?latitude=" + String(s.lat, 4) + "&longitude=" + String(s.lon, 4) +
                   "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m,wind_direction_10m,is_day"
                   "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
                   "&forecast_days=4&timezone=auto", doc))
    return false;
  const String zone = doc["timezone"] | "";
  const int offset = doc["utc_offset_seconds"] | 0;
  if (!zone.length()) return false;
  JsonObject now_ = doc["current"], daily = doc["daily"];
  if (!now_["temperature_2m"].isNull() && daily["time"].size() >= 4) {
    Weather w;
    w.ready = true;
    w.temp = now_["temperature_2m"] | 0.0f; w.feels = now_["apparent_temperature"] | w.temp;
    w.humidity = now_["relative_humidity_2m"] | 0; w.code = now_["weather_code"] | 0;
    w.wind = now_["wind_speed_10m"] | 0.0f; w.windFrom = now_["wind_direction_10m"] | 0.0f;
    w.day = (now_["is_day"] | 1) == 1;
    for (int i = 0; i < 4; i++) {
      Weather::Day &d = w.days[i];
      d.code = daily["weather_code"][i] | 0;
      d.high = daily["temperature_2m_max"][i] | 0.0f; d.low = daily["temperature_2m_min"][i] | 0.0f;
      d.rain = daily["precipitation_probability_max"][i] | 0;
      int year = 2000, month = 1, date = 1;
      sscanf(daily["time"][i] | "", "%d-%d-%d", &year, &month, &date);
      struct tm t = {};
      t.tm_year = year - 1900; t.tm_mon = month - 1; t.tm_mday = date; t.tm_hour = 12;
      mktime(&t);
      d.weekday = t.tm_wday;
    }
    const Settings after = snapshot();
    if (s.lat == after.lat && s.lon == after.lon) {
      xSemaphoreTake(dataGuard, portMAX_DELAY);
      weatherNow = w;
      xSemaphoreGive(dataGuard);
      redraw = true;
    }
  }
  xSemaphoreTake(guard, portMAX_DELAY);
  if (s.lat == settings.lat && s.lon == settings.lon && (zone != zoneName || offset != zoneOffset)) {
    zoneName = zone;
    zoneOffset = offset;
    zoneChanged = true;
  }
  xSemaphoreGive(guard);
  return true;
}
// Runs beside the main loop, so the screens and settings page never wait.
static void networkTask(void *) {
  uint32_t worldNext = 0, nearNext = 0, zoneNext = 0;
  for (;;) {
    if (fetchWanted) {
      fetchWanted = false;
      worldNext = nearNext = zoneNext = millis();
    }
    if (time(nullptr) > 1700000000 && WiFi.status() == WL_CONNECTED && !pageBusy()) {
      if ((int32_t)(millis() - zoneNext) >= 0) zoneNext = millis() + (fetchZone() ? 15UL : 5UL) * 60000UL;
      if ((int32_t)(millis() - worldNext) >= 0) worldNext = millis() + (fetchWorld() ? 300000UL : pageBusy() ? 5000UL : 120000UL);
      if ((int32_t)(millis() - nearNext) >= 0) nearNext = millis() + (fetchNear() ? 300000UL : pageBusy() ? 5000UL : 120000UL);
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// ==== Wi-Fi ====
static void startAP() {
  if (apMode) return;
  WiFi.mode(WIFI_AP_STA);
  if (apPassword.length() < 8) {  // made once, unique to this clock
    static const char LETTERS[] = "abcdefghjkmnpqrstuvwxyz23456789";
    apPassword = "";
    for (int i = 0; i < 8; i++) apPassword += LETTERS[esp_random() % (sizeof(LETTERS) - 1)];
    prefs.putString("appass", apPassword);
  }
  if (WiFi.softAP("RestlessEarth-Setup", apPassword.c_str())) {
    apMode = true;
    dns.start(53, "*", WiFi.softAPIP());
    Serial.printf("[Setup] RestlessEarth-Setup / %s / http://192.168.4.1/\n", apPassword.c_str());
  }
}
static void stopAP() {
  if (!apMode) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apMode = false;
}
static void connectHome() {
  const Settings s = snapshot();
  if (!s.ssid.length()) return;
  WiFi.begin(s.ssid.c_str(), s.password.c_str());
}
static void keepNetwork() {
  static uint32_t lastCheck = 0, lostSince = 0, retried = 0;
  static bool online = false;
  const uint32_t now = millis();
  if (now - lastCheck < 1000) return;
  lastCheck = now;
  if (WiFi.status() == WL_CONNECTED) {
    lostSince = 0;
    if (!online) {
      online = true;
      connectedAt = now;
      fetchWanted = redraw = true;
      MDNS.end();
      if (MDNS.begin("restlessearth")) MDNS.addService("http", "tcp", 80);
      Serial.printf("[WiFi] http://%s/\n", WiFi.localIP().toString().c_str());
    }
    if (apMode && now - connectedAt > 10UL * 60000UL) stopAP();
  } else {
    online = false;
    if (!lostSince) lostSince = now;
    // A router may take minutes to come back after a power cut: keep trying.
    if (now - retried > 30000UL) { retried = now; connectHome(); }
    if (!apMode && (!settings.ssid.length() || now - lostSince > 60000UL)) startAP();
  }
}

// ==== Settings page ====
static void reply(JsonDocument &d, int code = 200) {
  String out;
  serializeJson(d, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", out);
}
static void fail(const String &message, int code = 400) { JsonDocument d; d["error"] = message; reply(d, code); }
static void done(const String &message) { JsonDocument d; d["message"] = message; reply(d); }
static bool signedIn() {
  if (!pagePassword.length() || server.authenticate("quake", pagePassword.c_str())) return true;
  server.requestAuthentication(BASIC_AUTH, "Restless Earth", "Password needed");
  return false;
}
// Changes must come from our own page. Other websites cannot add this header.
static bool ownPage() {
  if (!signedIn()) return false;
  if (server.header("X-Quake") == "1") return true;
  fail("Reload the settings page and try again", 403);
  return false;
}
static String hhmm(int m) { char b[16]; snprintf(b, sizeof(b), "%02d:%02d", m / 60, m % 60); return b; }
static void sendState() {
  const Settings s = snapshot();
  JsonDocument d;
  const bool online = WiFi.status() == WL_CONNECTED;
  d["version"] = VERSION; d["connected"] = online; d["ip"] = online ? WiFi.localIP().toString() : String("192.168.4.1");
  d["network"] = online ? WiFi.SSID() : String(""); d["locked"] = pagePassword.length() > 0;
  d["siteName"] = s.site; d["lat"] = s.lat; d["lon"] = s.lon;
  d["view"] = s.view; d["rotation"] = s.rotation; d["rotateSeconds"] = s.rotateSeconds; d["leftMode"] = s.leftMode;
  d["scheme"] = s.scheme; d["theme"] = s.theme; d["units"] = s.units; d["nearKm"] = s.nearKm; d["minMag"] = s.minMag;
  d["alertOn"] = s.alertOn; d["alertMag"] = s.alertMag; d["alertKm"] = s.alertKm;
  d["clock24"] = s.clock24; d["motion"] = s.motion;
  d["nightOn"] = s.nightOn; d["nightStart"] = hhmm(s.nightStart); d["nightEnd"] = hhmm(s.nightEnd);
  d["nightLevel"] = s.nightLevel; d["tiltLeft"] = tiltLeft; d["tiltRight"] = tiltRight;
  xSemaphoreTake(dataGuard, portMAX_DELAY);
  d["dayCount"] = worldFeed.day; d["nearCount"] = nearFeed.week; d["loaded"] = worldFeed.fetched > 0;
  if (worldFeed.count) {
    d["lastMag"] = serialized(String(worldList[0].mag, 1));
    d["lastPlace"] = String(worldList[0].place);
    d["lastTime"] = (long)worldList[0].time;
  }
  xSemaphoreGive(dataGuard);
  reply(d);
}
static bool flag(const char *name, bool old) { return server.hasArg(name) ? server.arg(name) == "1" : old; }
static int pick(const char *name, int old, int low, int high) {
  return server.hasArg(name) ? constrain((int)server.arg(name).toInt(), low, high) : old;
}
static int minutesArg(const char *name, int old) {
  int h, m;
  return server.hasArg(name) && sscanf(server.arg(name).c_str(), "%d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60
             ? h * 60 + m : old;
}
static void saveSettings() {
  Settings s = snapshot();
  const Settings before = s;
  if (server.hasArg("lat") || server.hasArg("lon")) {
    const double lat = server.arg("lat").toDouble(), lon = server.arg("lon").toDouble();
    if (!server.arg("lat").length() || !server.arg("lon").length() || !isfinite(lat) || !isfinite(lon) ||
        fabs(lat) > 90 || fabs(lon) > 180) { fail("Check the latitude and longitude"); return; }
    s.lat = lat; s.lon = lon;
  }
  if (server.hasArg("siteName")) {
    String name = server.arg("siteName");
    name.trim();
    if (!name.length()) { fail("Give the location a name"); return; }
    s.site = name.substring(0, 64);
  }
  s.view = pick("view", s.view, 0, VIEW_END - 1);
  s.theme = pick("theme", s.theme, 0, THEME_COUNT - 1);
  s.rotation = pick("rotation", s.rotation, 0, (1 << VIEW_END) - 1) & ALL_VIEWS;
  if (s.view == VIEW_ROTATE && !s.rotation) { fail("Tick at least one view to rotate"); return; }
  s.rotateSeconds = pick("rotateSeconds", s.rotateSeconds, 10, 60);
  s.leftMode = pick("leftMode", s.leftMode, 0, 1); s.scheme = pick("scheme", s.scheme, 0, 2);
  s.units = pick("units", s.units, 0, 1); s.minMag = pick("minMag", s.minMag, 0, 1);
  s.nearKm = nearChoice(pick("nearKm", s.nearKm, 300, 2000));
  s.alertOn = flag("alertOn", s.alertOn); s.alertMag = pick("alertMag", s.alertMag, 2, 6);
  s.alertKm = pick("alertKm", s.alertKm, 50, 1000);
  s.clock24 = flag("clock24", s.clock24); s.motion = flag("motion", s.motion);
  s.nightOn = flag("nightOn", s.nightOn);
  s.nightStart = minutesArg("nightStart", s.nightStart); s.nightEnd = minutesArg("nightEnd", s.nightEnd);
  s.nightLevel = pick("nightLevel", s.nightLevel, 0, 2);
  tiltLeft = pick("tiltLeft", tiltLeft, -TILT_MAX, TILT_MAX);
  tiltRight = pick("tiltRight", tiltRight, -TILT_MAX, TILT_MAX);
  const bool moved = s.lat != before.lat || s.lon != before.lon;
  const bool newNear = moved || s.nearKm != before.nearKm, newWorld = s.minMag != before.minMag;
  xSemaphoreTake(guard, portMAX_DELAY);
  settings = s;
  if (moved) { zoneName = ""; zoneOffset = 0; zoneChanged = true; }
  xSemaphoreGive(guard);
  xSemaphoreTake(dataGuard, portMAX_DELAY);
  if (newNear) nearFeed = Feed();
  if (moved) weatherNow = Weather();
  if (newWorld) worldFeed = Feed();
  xSemaphoreGive(dataGuard);
  savePrefs();
  if (newNear || newWorld) fetchWanted = true;
  redraw = true;
  done("Saved. No restart needed.");
}
static void searchPlaces() {
  static uint32_t last = 0;
  String q = server.arg("q");
  q.trim();
  if (q.length() < 3 || q.length() > 100) { fail("Type at least three letters"); return; }
  if (WiFi.status() != WL_CONNECTED) { fail("Connect to Wi-Fi first", 503); return; }
  if (last && millis() - last < 1500) { fail("One moment, then search again", 429); return; }
  last = millis();
  static const char HEX_DIGITS[] = "0123456789ABCDEF";
  String encoded;
  for (unsigned i = 0; i < q.length(); i++) {
    const uint8_t c = q[i];
    if (isalnum(c)) encoded += (char)c;
    else { encoded += '%'; encoded += HEX_DIGITS[c >> 4]; encoded += HEX_DIGITS[c & 15]; }
  }
  JsonDocument filter, doc;
  filter[0]["display_name"] = true; filter[0]["lat"] = true; filter[0]["lon"] = true; filter[0]["address"] = true;
  if (!getJson("https://nominatim.openstreetmap.org/search?format=jsonv2&addressdetails=1&limit=5&q=" + encoded, doc, &filter)) {
    fail("Place search is not available just now", 502);
    return;
  }
  reply(doc);
}
static void scanNetworks() {
  if (WiFi.status() != WL_CONNECTED) WiFi.disconnect(false, false);
  const int n = WiFi.scanNetworks(false, false);
  if (n < 0) { fail("Scan failed. Try again or type the name.", 503); return; }
  JsonDocument d;
  JsonArray list = d["networks"].to<JsonArray>();
  for (int i = 0; i < n && list.size() < 30; i++) {
    const String name = WiFi.SSID(i);
    bool seen = !name.length();
    for (JsonObject o : list) seen = seen || o["ssid"].as<String>() == name;
    if (seen) continue;
    JsonObject o = list.add<JsonObject>();
    o["ssid"] = name; o["rssi"] = WiFi.RSSI(i);
  }
  WiFi.scanDelete();
  reply(d);
}
static void saveWifi() {
  String ssid = server.arg("ssid"), pw = server.arg("password");
  if (!ssid.length() || ssid.length() > 32 || pw.length() > 63 || (pw.length() && pw.length() < 8)) {
    fail("Enter the network name and its password (8 characters or more)");
    return;
  }
  xSemaphoreTake(guard, portMAX_DELAY);
  settings.ssid = ssid;
  settings.password = pw;
  xSemaphoreGive(guard);
  savePrefs();
  done("Saved. Connecting now. The address for this page will appear on the clock.");
  delay(300);
  WiFi.disconnect(false, false);
  connectHome();
}
static void savePassword() {
  const String next = server.arg("password");
  if (next.length() && (next.length() < 6 || next.length() > 32)) { fail("Use 6 to 32 characters"); return; }
  for (unsigned i = 0; i < next.length(); i++)
    if (next[i] < 33 || next[i] > 126) { fail("Use letters, numbers and symbols, without spaces"); return; }
  pagePassword = next;
  prefs.putString("webpass", pagePassword);
  done(next.length() ? "Password saved. Sign in with the name quake." : "Password removed.");
}
static void initWeb() {
  server.on("/", HTTP_GET, []() { pageUsed(); if (signedIn()) server.send_P(200, "text/html; charset=utf-8", WEB_UI); });
  server.on("/setup", HTTP_GET, []() { pageUsed(); if (signedIn()) server.send_P(200, "text/html; charset=utf-8", WEB_UI); });
  server.on("/api/state", HTTP_GET, []() { if (signedIn()) sendState(); });
  server.on("/api/search", HTTP_GET, []() { pageUsed(); if (signedIn()) searchPlaces(); });
  server.on("/api/wifi/scan", HTTP_GET, []() { pageUsed(); if (signedIn()) scanNetworks(); });
  server.on("/api/settings", HTTP_POST, []() { pageUsed(); if (ownPage()) saveSettings(); });
  server.on("/api/wifi", HTTP_POST, []() { pageUsed(); if (ownPage()) saveWifi(); });
  server.on("/api/password", HTTP_POST, []() { pageUsed(); if (ownPage()) savePassword(); });
  server.onNotFound([]() {
    if (apMode && server.client().localIP() == WiFi.softAPIP()) {
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "");
    } else server.send(404, "text/plain", "Not found");
  });
  static const char *headers[] = {"X-Quake"};
  server.collectHeaders(headers, 1);
  server.begin();
}

// ==== Screens ====
static int brightnessFor(time_t now, const Settings &s) {
  if (!s.nightOn || now < 1700000000 || s.nightStart == s.nightEnd) return 100;
  struct tm t;
  localtime_r(&now, &t);
  const int m = t.tm_hour * 60 + t.tm_min;
  const bool night = s.nightStart < s.nightEnd ? m >= s.nightStart && m < s.nightEnd : m >= s.nightStart || m < s.nightEnd;
  return !night ? 100 : s.nightLevel == 2 ? 0 : s.nightLevel == 1 ? 25 : 50;
}
static int activeView(const Settings &s) {
  if (s.view != VIEW_ROTATE) return s.view;
  int list[VIEW_END], n = 0;
  for (int i = 0; i < VIEW_END; i++)
    if (s.rotation & (1 << i)) list[n++] = i;
  return n ? list[(millis() / (s.rotateSeconds * 1000UL)) % n] : VIEW_LATEST;
}
// A fresh quake close by, or a very large one anywhere, takes over for a minute.
static void watchForAlert(Frame &f, const Settings &s, uint32_t ms) {
  static uint32_t shownUpTo = 0, since = 0;
  static Quake shown;
  if (s.alertOn) {
    const Quake *found = nullptr;
    auto look = [&](const Quake &q, bool wanted) {
      if (wanted && q.time > shownUpTo && f.now - (time_t)q.time < 1800 && (!found || q.time > found->time)) found = &q;
    };
    for (int i = 0; i < f.near->count; i++)
      look(f.nearList[i], f.nearList[i].mag >= s.alertMag && kmBetween(s.lat, s.lon, f.nearList[i].lat, f.nearList[i].lon) <= s.alertKm);
    for (int i = 0; i < f.world->count; i++) look(f.worldList[i], f.worldList[i].mag >= 6.5f);
    if (found) { shown = *found; shownUpTo = found->time; since = ms ? ms : 1; redraw = true; }
  }
  f.alert = s.alertOn && since && ms - since < 60000UL;
  if (f.alert) f.alertQuake = shown;
  else since = 0;
}
static void updateScreens() {
  static uint32_t lastLeft = 0, lastRight = 0, lastSecond = 0, lastOnline = 0;
  static int lastView = -1;
  static bool setupShown = false, wasAlert = false;
  static double plateLat = 999, plateLon = 999;
  static Frame f;
  const Settings s = snapshot();
  const uint32_t ms = millis();
  const time_t now = time(nullptr);
  const bool haveTime = now > 1700000000;
  if (zoneChanged) {
    zoneChanged = false;
    applyZone();
    xSemaphoreTake(guard, portMAX_DELAY);
    const int offset = zoneOffset;
    xSemaphoreGive(guard);
    prefs.putString("zone", shownZone);
    prefs.putInt("zoneoff", offset);
    redraw = true;
  }
  if (s.lat != plateLat || s.lon != plateLon) {
    plateLat = s.lat; plateLon = s.lon;
    f.plateDistance = plateKm(s.lat, s.lon, f.plateBearing);
    redraw = true;
  }
  const bool force = redraw;
  redraw = false;
  const int level = brightnessFor(now, s);
  const bool relight = level != brightness;
  brightness = level;
  colourScheme = s.scheme;
  if (WiFi.status() == WL_CONNECTED) lastOnline = ms;
  const bool needSetup = apMode && WiFi.status() != WL_CONNECTED && (!s.ssid.length() || ms - lastOnline > 120000UL);
  // Coloured tints need dark ground, so the paper theme steps aside for them.
  const int theme = s.scheme && s.theme == THEME_PAPER ? THEME_STATION : s.theme;
  // Living Sky follows the season and the sun. Tinted colours use its night side.
  useTheme(theme, seasonAt(now, s.lat), s.scheme || sunDown(now, s.lat, s.lon));
  // Pale screens blink when animated, so the paper theme holds still.
  const bool motion = s.motion && theme != THEME_PAPER;
  f.look.clock24 = s.clock24; f.look.motion = motion; f.look.miles = s.units == 0;
  f.now = now; f.ms = motion ? (ms ? ms : 1) : 0; f.lat = s.lat; f.lon = s.lon;
  f.note = worldNote; f.nearNote = nearNote; f.weather = &weatherNow;
  f.nearKm = s.nearKm; f.minMag = s.minMag ? 4.5f : 2.5f;
  f.world = &worldFeed; f.near = &nearFeed; f.worldList = worldList; f.nearList = nearList;
  const int view = activeView(s);
  xSemaphoreTake(dataGuard, portMAX_DELAY);
  if (haveTime) watchForAlert(f, s, ms);
  if (f.alert != wasAlert) redraw = true;
  wasAlert = f.alert;
  const uint32_t every = !motion ? 10000UL : (view == VIEW_WAVES || f.alert) ? 200UL
                         : (view == VIEW_GLOBE || view == VIEW_DRUM) ? 400UL : 1000UL;
  const bool drawRightNow = force || relight || view != lastView || needSetup != setupShown || (!needSetup && ms - lastRight >= every);
  const bool clockShowing = s.leftMode == 1 || view == VIEW_GLOBE;
  const bool drawLeftNow = force || relight || view != lastView ||
                           ((uint32_t)now != lastSecond && (clockShowing || ms - lastLeft >= 10000UL));
  f.address[0] = 0;
  if (WiFi.status() == WL_CONNECTED && ms - connectedAt < 30000UL)
    strlcpy(f.address, WiFi.localIP().toString().c_str(), sizeof(f.address));
  if (drawLeftNow) {
    lastLeft = ms; lastSecond = now;
    if (!haveTime) present(leftTft, [](Adafruit_GFX &t) { message(t, "RESTLESS", "EARTH"); });
    else present(leftTft, [&](Adafruit_GFX &t) {
      // Until the welcome address has gone, the clock shows it.
      if (s.leftMode == 1 || f.address[0]) drawClock(t, f);
      else drawLeft(t, view, f);
    });
  }
  if (drawRightNow) {
    lastRight = ms; setupShown = needSetup;
    if (needSetup) present(rightTft, [&](Adafruit_GFX &t) { drawSetup(t, apPassword); });
    else if (!haveTime) present(rightTft, [](Adafruit_GFX &t) { message(t, "SYNCING", "TIME"); });
    else present(rightTft, [&](Adafruit_GFX &t) { drawRight(t, view, f); });
  }
  xSemaphoreGive(dataGuard);
  lastView = view;
}
// Holding the BOOT button for five seconds removes a forgotten page password.
static void checkResetButton() {
  static uint32_t since = 0;
  static bool finished = false;
  if (digitalRead(0) == HIGH) { since = 0; finished = false; return; }
  if (!since) { since = millis(); return; }
  if (finished || millis() - since < 5000UL) return;
  finished = true;
  pagePassword = "";
  prefs.remove("webpass");
  present(rightTft, [](Adafruit_GFX &t) { message(t, "PASSWORD", "REMOVED"); });
  delay(3000);
  redraw = true;
}

void setup() {
  useTheme(THEME_STATION);
  buildGlobe();
  Serial.begin(115200);
  delay(250);
  guard = xSemaphoreCreateMutex();
  dataGuard = xSemaphoreCreateMutex();
  downloading = xSemaphoreCreateMutex();
  loadPrefs();
  pinMode(0, INPUT_PULLUP);
  SPI.begin(18, -1, 23, -1);
  pinMode(5, OUTPUT); pinMode(16, OUTPUT);
  digitalWrite(5, HIGH); digitalWrite(16, HIGH);
  rightTft.begin(27000000);
  leftTft.begin(27000000);
  present(rightTft, [](Adafruit_GFX &t) { message(t, "RESTLESS", "EARTH"); });
  present(leftTft, [](Adafruit_GFX &t) { message(t, "RESTLESS", "EARTH"); });
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  // Time sync is started no matter what, so it recovers whenever Wi-Fi does.
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  applyZone();
  connectHome();
  if (!settings.ssid.length()) startAP();
  initWeb();
  xTaskCreatePinnedToCore(networkTask, "network", 16384, nullptr, 1, nullptr, 0);
}
void loop() {
  server.handleClient();
  if (apMode) dns.processNextRequest();
  checkResetButton();
  keepNetwork();
  updateScreens();
  delay(5);
}
