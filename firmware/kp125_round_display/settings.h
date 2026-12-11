// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 12113775 Canada Inc.
//
// Everything the settings page can change, saved in flash (NVS). secrets.h is optional: when it
// exists it only provides the starting values, used until something is saved from the page.
#pragma once
#include <Preferences.h>

const size_t MAX_PLUGS = 8;
const size_t MAX_TASKS = MAX_PLUGS + 1;

struct PlugCfg { char name[13]; char ip[16]; };

// Stored as one block: only ever ADD fields at the end, so older saved settings still load.
struct Settings {
  char wifiSsid[33], wifiPass[65];
  char kasaUser[65], kasaPass[65];
  PlugCfg plugs[MAX_PLUGS];
  uint8_t nPlugs;
  uint8_t pages;                  // bit n = page n (enum Page) is shown
  uint8_t homePage;               // shown at start-up and returned to
  uint8_t dayBright, nightBright, nightFrom, nightTo;
  int8_t printerPlug;             // index in plugs[], -1 = none
  uint16_t returnSec;             // 0 = never return by itself
  float maxW, rate, tempOffset;
  char currency[4], tz[48], ntp[48];
  char nasUrl[96], nasKey[80], deviceId[33];
  char reserved[3];               // was padding in saved settings: keeps the fields below clean
  uint16_t pageSec[7];            // rotation: seconds on each page (enum Page)
  uint8_t rotate;                 // 1 = move through the pages by itself
  // air-quality alert levels. pmBand: PM2.5 text is green up to [0], amber up to [1], red above.
  // airTint: the background starts to redden at [2k] and is fully red at [2k+1]; k = PM2.5, VOC, NOx, CO2.
  float pmBand[2];
  float airTint[8];
};
Settings cfg;

static void setStr(char* dst, size_t n, const char* src) { strlcpy(dst, src ? src : "", n); }
#define SET_STR(field, value) setStr(field, sizeof(field), value)

void defaultSettings(Settings& s) {
  memset(&s, 0, sizeof(s));
  s.pages = 0x7F;
  s.dayBright = 255; s.nightBright = 12; s.nightFrom = 22; s.nightTo = 7;
  s.printerPlug = -1;
  s.returnSec = 20;
  s.maxW = 1440;                  // 15 A x 120 V x 80% continuous-load limit
  s.rate = 0.11142f;
  SET_STR(s.currency, "$");
  SET_STR(s.tz, "EST5EDT,M3.2.0,M11.1.0");
  SET_STR(s.ntp, "pool.ntp.org");
  SET_STR(s.deviceId, "air-station");
  for (auto& t : s.pageSec) t = 10;
  s.pageSec[1] = 20;              // air quality: more to read
  // PM2.5: EPA 2024 "Good" <= 9, amber to 35; tint from 15 (WHO 24 h guideline) to 55 (EPA "Unhealthy").
  // CO2 from 1000 ppm (Health Canada). VOC / NOx are relative indexes with no standard: estimates.
  s.pmBand[0] = 9;  s.pmBand[1] = 35;
  const float tint[8] = {15, 55, 150, 400, 50, 250, 1000, 2000};
  memcpy(s.airTint, tint, sizeof(tint));
#ifdef WIFI_SSID
  SET_STR(s.wifiSsid, WIFI_SSID);
  SET_STR(s.wifiPass, WIFI_PASS);
#endif
#ifdef KASA_USER
  SET_STR(s.kasaUser, KASA_USER);
  SET_STR(s.kasaPass, KASA_PASS);
#endif
#ifdef PLUGS_INIT
  const struct { const char* name; const char* ip; } seed[] = { PLUGS_INIT };
  for (size_t i = 0; i < sizeof(seed) / sizeof(seed[0]) && i < MAX_PLUGS; i++) {
    SET_STR(s.plugs[i].name, seed[i].name);
    SET_STR(s.plugs[i].ip, seed[i].ip);
    if (strcmp(seed[i].name, "Bambu") == 0) s.printerPlug = i;
    s.nPlugs = i + 1;
  }
#endif
#ifdef NAS_INGEST_URL
  SET_STR(s.nasUrl, NAS_INGEST_URL);
  SET_STR(s.nasKey, NAS_API_KEY);
  SET_STR(s.deviceId, AIR_DEVICE_ID);
#endif
}

void loadSettings() {
  defaultSettings(cfg);
  Preferences p;
  if (!p.begin("cfg", true)) return;      // nothing saved yet
  size_t n = p.getBytesLength("s");
  if (n > 0 && n <= sizeof(cfg)) p.getBytes("s", &cfg, n);
  p.end();
  if (cfg.nPlugs > MAX_PLUGS) cfg.nPlugs = 0;
  for (auto& t : cfg.pageSec) if (t < 3) t = 10;
}

bool saveSettings(const Settings& s) {
  Preferences p;
  if (!p.begin("cfg", false)) return false;
  bool ok = p.putBytes("s", &s, sizeof(s)) == sizeof(s);
  p.end();
  return ok;
}
