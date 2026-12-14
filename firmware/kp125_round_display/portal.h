// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 12113775 Canada Inc.
//
// Settings page served by the display. Plain HTTP (owner's accepted exception), so it is:
//  - off until a finger is held on the screen, closed again after PORTAL_MS or another hold;
//  - on the home Wi-Fi when connected, otherwise on a WPA2 hotspot with a random password;
//  - behind a one-time 6-digit code shown on the screen (PORTAL_TRIES wrong guesses close it);
//  - strict about Host (no DNS rebinding) and about writes (JSON + custom header, SameSite cookie);
//  - write-only for passwords and keys: they are never sent back.
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>
#include "settings.h"
#include "portal_page.h"

const uint32_t PORTAL_MS = 10UL * 60000;
const int PORTAL_TRIES = 5;

// One plug test at a time; the web side asks, the poll task (which owns all plug traffic) answers.
struct PlugTest {
  volatile uint8_t state = 0;      // 0 idle, 1 requested, 2 done
  char ip[16], user[65], pass[65];
  bool ok = false;
  float w = 0;
  char err[100];
};
PlugTest plugTest;

namespace portal {

volatile bool open = false, ap = false;
bool firstSetup = false;           // nothing configured: stays open
WebServer server(80);
DNSServer dns;
char code[7], session[33], apSsid[16], apPass[11], address[16];
uint32_t openedAt = 0, restartAt = 0, lastTest = 0;
bool closeAsked = false;           // close once the current request is finished
int wrong = 0;

static void randomText(char* out, size_t n, const char* alphabet) {
  size_t len = strlen(alphabet);
  for (size_t i = 0; i + 1 < n; i++) out[i] = alphabet[esp_random() % len];
  out[n - 1] = 0;
}

static void headers() {
  server.sendHeader("Content-Security-Policy",
                    "default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self'; "
                    "form-action 'self'; base-uri 'none'; frame-ancestors 'none'");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.sendHeader("Referrer-Policy", "no-referrer");
  server.sendHeader("X-Frame-Options", "DENY");
  server.sendHeader("Permissions-Policy", "camera=(), microphone=(), geolocation=()");
  server.sendHeader("Cache-Control", "no-store");
}

static void reply(int status, const char* error = nullptr) {
  headers();
  JsonDocument d;
  if (error) d["error"] = error; else d["ok"] = true;
  String out;
  serializeJson(d, out);
  server.send(status, "application/json", out);
}

static bool hostOk() {
  String h = server.hostHeader();
  return h == address || h == String(address) + ":80";
}

static bool signedIn() {
  if (!session[0]) return false;
  String c = server.header("Cookie");
  return c.indexOf(String("s=") + session) >= 0;
}

// Guard for every /api call; writes also need our own header, which another site cannot add
static bool allow(bool needSession) {
  if (!hostOk()) { reply(403, "Wrong address."); return false; }
  if (server.method() == HTTP_POST &&
      (server.header("X-Settings") != "1" || !server.header("Content-Type").startsWith("application/json") ||
       server.arg("plain").length() > 4096)) { reply(400, "Bad request."); return false; }
  if (needSession && !signedIn()) { reply(401, "Enter the code first."); return false; }
  return true;
}

static void handleLogin() {
  if (!allow(false)) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) return reply(400, "Bad request.");
  if (closeAsked || strcmp(d["code"] | "", code) != 0) {
    delay(500);
    if (++wrong >= PORTAL_TRIES) {
      reply(403, "Too many wrong codes. The page is now closed.");
      if (firstSetup) { wrong = 0; randomText(code, sizeof(code), "0123456789"); }
      else closeAsked = true;
      return;
    }
    return reply(403, "Wrong code.");
  }
  wrong = 0;
  randomText(session, sizeof(session), "0123456789abcdef");
  server.sendHeader("Set-Cookie", String("s=") + session + "; Path=/; HttpOnly; SameSite=Strict");
  reply(200);
}

static void handleConfig() {
  if (!allow(true)) return;
  JsonDocument d;
  d["air"] = (bool)ENABLE_AIR_QUALITY;
  d["wifiSsid"] = cfg.wifiSsid; d["kasaUser"] = cfg.kasaUser;
  d["currency"] = cfg.currency; d["tz"] = cfg.tz; d["ntp"] = cfg.ntp;
  d["nasUrl"] = cfg.nasUrl; d["deviceId"] = cfg.deviceId;
  d["returnSec"] = cfg.returnSec;
  d["rotate"] = cfg.rotate != 0;
  for (uint16_t t : cfg.pageSec) d["pageSec"].add(t);
  d["dayBright"] = cfg.dayBright; d["nightBright"] = cfg.nightBright;
  d["nightFrom"] = cfg.nightFrom; d["nightTo"] = cfg.nightTo;
  d["maxW"] = cfg.maxW; d["rate"] = serialized(String(cfg.rate, 5));
  d["tempOffset"] = serialized(String(cfg.tempOffset, 1));
  for (float v : cfg.pmBand) d["pmBand"].add(serialized(String(v, 1)));
  for (float v : cfg.airTint) d["airTint"].add(serialized(String(v, 1)));
  d["pages"] = cfg.pages; d["homePage"] = cfg.homePage; d["printerPlug"] = cfg.printerPlug;
  d["has"]["wifiPass"] = cfg.wifiPass[0] != 0;
  d["has"]["kasaPass"] = cfg.kasaPass[0] != 0;
  d["has"]["nasKey"] = cfg.nasKey[0] != 0;
  JsonArray plugs = d["plugs"].to<JsonArray>();
  for (size_t i = 0; i < cfg.nPlugs; i++) {
    JsonObject p = plugs.add<JsonObject>();
    p["name"] = cfg.plugs[i].name;
    p["ip"] = cfg.plugs[i].ip;
  }
  String out;
  serializeJson(d, out);
  headers();
  server.send(200, "application/json", out);
}

// Printable ASCII only (the display fonts have nothing else) that fits the field
static bool text(JsonVariantConst v, char* out, size_t n, bool required) {
  const char* s = v | (const char*)nullptr;
  if (!s || strlen(s) >= n || (required && !*s)) return false;
  for (const char* c = s; *c; c++) if (*c < 32 || *c > 126) return false;
  strlcpy(out, s, n);
  return true;
}

// Passwords may hold any bytes except control characters; blank keeps the saved one
static bool secret(JsonVariantConst v, char* out, size_t n) {
  const char* s = v | "";
  if (strlen(s) >= n) return false;
  for (const char* c = s; *c; c++) if ((uint8_t)*c < 32) return false;
  if (*s) strlcpy(out, s, n);
  return true;
}

static bool privateIp(const char* s) {
  IPAddress ip;
  if (!ip.fromString(s)) return false;
  return ip[0] == 10 || (ip[0] == 192 && ip[1] == 168) || (ip[0] == 172 && ip[1] >= 16 && ip[1] <= 31);
}

template <typename T>
static bool number(JsonVariantConst v, double lo, double hi, T& out) {
  if (!v.is<double>()) return false;
  double x = v.as<double>();
  if (!(x >= lo && x <= hi)) return false;
  out = (T)x;
  return true;
}

// Fills s from the request, starting from the saved settings; returns what is wrong, or nullptr
static const char* parse(JsonDocument& d, Settings& s) {
  s = cfg;
  if (!text(d["wifiSsid"], s.wifiSsid, sizeof(s.wifiSsid), true)) return "Check the network name.";
  if (!secret(d["wifiPass"], s.wifiPass, sizeof(s.wifiPass))) return "The Wi-Fi password is too long.";
  bool newSsid = strcmp(s.wifiSsid, cfg.wifiSsid) != 0;
  if (d["wifiOpen"] | false) s.wifiPass[0] = 0;
  else if (newSsid && !*(d["wifiPass"] | "")) return "Enter the password for the new network.";
  if (s.wifiPass[0] && strlen(s.wifiPass) < 8) return "A Wi-Fi password has at least 8 characters.";

  if (!text(d["kasaUser"], s.kasaUser, sizeof(s.kasaUser), false)) return "Check the TP-Link email.";
  if (!secret(d["kasaPass"], s.kasaPass, sizeof(s.kasaPass))) return "The TP-Link password is too long.";
  if (strcmp(s.kasaUser, cfg.kasaUser) != 0 && !*(d["kasaPass"] | ""))
    return "Enter the password for the new TP-Link account.";

  JsonArrayConst plugs = d["plugs"].as<JsonArrayConst>();
  if (plugs.isNull() || plugs.size() > MAX_PLUGS) return "Up to 8 plugs.";
  memset(s.plugs, 0, sizeof(s.plugs));
  s.nPlugs = 0;
  for (JsonObjectConst p : plugs) {
    PlugCfg& out = s.plugs[s.nPlugs++];
    if (!text(p["name"], out.name, sizeof(out.name), true)) return "Each plug needs a plain name of 1 to 12 characters.";
    if (!text(p["ip"], out.ip, sizeof(out.ip), true) || !privateIp(out.ip))
      return "Each plug needs a home-network IP address, like 192.168.1.20.";
  }

  if (!number(d["pages"], 0, 127, s.pages)) return "Check the pages.";
  s.pages |= 1;
  if (!number(d["homePage"], 0, 6, s.homePage) || !(s.pages & (1 << s.homePage)))
    return "The home page must be one of the shown pages.";
  if (!number(d["returnSec"], 0, 3600, s.returnSec)) return "Return time is 0 to 3600 seconds.";
  s.rotate = (d["rotate"] | false) ? 1 : 0;
  for (size_t i = 0; i < 7; i++)
    if (!number(d["pageSec"][i], 3, 600, s.pageSec[i])) return "Each page time is 3 to 600 seconds.";
  if (!number(d["dayBright"], 10, 255, s.dayBright) || !number(d["nightBright"], 0, 255, s.nightBright))
    return "Check the brightness values.";
  if (!number(d["nightFrom"], 0, 23, s.nightFrom) || !number(d["nightTo"], 0, 23, s.nightTo))
    return "Night hours are 0 to 23.";
  if (!number(d["maxW"], 100, 20000, s.maxW)) return "Gauge maximum is 100 to 20000 watts.";
  if (!number(d["rate"], 0, 10, s.rate)) return "Check the price per kWh.";
  if (!text(d["currency"], s.currency, sizeof(s.currency), true)) return "Use a plain currency symbol, like $.";
  if (!text(d["tz"], s.tz, sizeof(s.tz), true)) return "Check the time zone rule.";
  if (!text(d["ntp"], s.ntp, sizeof(s.ntp), true)) return "Check the time server.";

#if ENABLE_AIR_QUALITY
  if (!number(d["tempOffset"], -20, 20, s.tempOffset)) return "Temperature correction is -20 to 20.";
  for (size_t i = 0; i < 2; i++)
    if (!number(d["pmBand"][i], 0, 1000, s.pmBand[i])) return "Check the PM2.5 colour limits.";
  if (s.pmBand[0] >= s.pmBand[1]) return "The PM2.5 amber limit must be above the green limit.";
  for (size_t i = 0; i < 8; i++)
    if (!number(d["airTint"][i], 0, 10000, s.airTint[i])) return "Check the alert levels.";
  for (size_t i = 0; i < 8; i += 2)
    if (s.airTint[i] >= s.airTint[i + 1]) return "Each alert's full-red level must be above its start level.";
  if (!text(d["nasUrl"], s.nasUrl, sizeof(s.nasUrl), false) ||
      (s.nasUrl[0] && strncmp(s.nasUrl, "http://", 7) && strncmp(s.nasUrl, "https://", 8)))
    return "The upload address starts with http:// or https://.";
#ifndef HAS_NAS_CA
  if (!strncmp(s.nasUrl, "https://", 8)) return "An https:// address needs NAS_CA in secrets.h (see the setup guide).";
#endif
  if (!secret(d["nasKey"], s.nasKey, sizeof(s.nasKey))) return "The upload key is too long.";
  // a saved key must never follow a changed address
  if (s.nasUrl[0] && strcmp(s.nasUrl, cfg.nasUrl) != 0 && !*(d["nasKey"] | ""))
    return "Enter the upload key for the new address.";
  if (!text(d["deviceId"], s.deviceId, sizeof(s.deviceId), true)) return "Check the device name.";
#endif
  if (!number(d["printerPlug"], -1, MAX_PLUGS - 1, s.printerPlug) || s.printerPlug >= (int)s.nPlugs) s.printerPlug = -1;
  return nullptr;
}

static void handleSave() {
  if (!allow(true)) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) return reply(400, "Bad request.");
  static Settings s;
  if (const char* problem = parse(d, s)) return reply(400, problem);
  if (!saveSettings(s)) return reply(500, "Could not save.");
  reply(200);
  restartAt = millis() + 1500;
}

static void handleTestStart() {
  if (!allow(true)) return;
  if (ap) return reply(409, "Save the Wi-Fi settings first, then test from your home network.");
  if (plugTest.state == 1 || (lastTest && millis() - lastTest < 5000)) return reply(429, "Wait a few seconds.");
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) return reply(400, "Bad request.");
  if (!text(d["ip"], plugTest.ip, sizeof(plugTest.ip), true) || !privateIp(plugTest.ip))
    return reply(400, "Enter a home-network IP address.");
  strlcpy(plugTest.user, cfg.kasaUser, sizeof(plugTest.user));
  strlcpy(plugTest.pass, cfg.kasaPass, sizeof(plugTest.pass));
  const char* typed = d["kasaUser"] | "";
  if (strlen(typed) < sizeof(plugTest.user) && *(d["kasaPass"] | "")) {   // test an unsaved login
    strlcpy(plugTest.user, typed, sizeof(plugTest.user));
    secret(d["kasaPass"], plugTest.pass, sizeof(plugTest.pass));
  }
  lastTest = millis();
  plugTest.state = 1;
  reply(200);
}

static void handleTestResult() {
  if (!allow(true)) return;
  JsonDocument d;
  d["done"] = plugTest.state == 2;
  d["ok"] = plugTest.ok;
  d["w"] = plugTest.w;
  d["error"] = plugTest.state == 2 ? plugTest.err : "";
  String out;
  serializeJson(d, out);
  headers();
  server.send(200, "application/json", out);
}

static void asset(const char* type, const char* body) {
  headers();
  server.send_P(200, type, body);
}

static void routes() {
  static bool done = false;
  if (done) return;
  done = true;
  static const char* wanted[] = {"Cookie", "X-Settings", "Content-Type"};
  server.collectHeaders(wanted, 3);
  server.on("/", HTTP_GET, [] { asset("text/html; charset=utf-8", PAGE_HTML); });
  server.on("/app.css", HTTP_GET, [] { asset("text/css", PAGE_CSS); });
  server.on("/app.js", HTTP_GET, [] { asset("text/javascript", PAGE_JS); });
  server.on("/api/login", HTTP_POST, handleLogin);
  server.on("/api/config", HTTP_GET, handleConfig);
  server.on("/api/save", HTTP_POST, handleSave);
  server.on("/api/test", HTTP_POST, handleTestStart);
  server.on("/api/test", HTTP_GET, handleTestResult);
  server.onNotFound([] {
    headers();
    if (ap) {                                  // phones probe other names: send them to the page
      server.sendHeader("Location", String("http://") + address + "/");
      server.send(302, "text/plain", "");
    } else server.send(404, "text/plain", "Not found");
  });
}

void start() {
  if (open) return;
  bool useAp = WiFi.status() != WL_CONNECTED;
  ap = useAp;                                  // tells the poll task to leave Wi-Fi alone
  if (useAp) {
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    uint8_t mac[6];
    WiFi.softAPmacAddress(mac);
    snprintf(apSsid, sizeof(apSsid), "KP125-%02X%02X", mac[4], mac[5]);
    randomText(apPass, sizeof(apPass), "abcdefghjkmnpqrstuvwxyz23456789");
    WiFi.softAP(apSsid, apPass);
    delay(100);
    strlcpy(address, WiFi.softAPIP().toString().c_str(), sizeof(address));
    dns.start(53, "*", WiFi.softAPIP());
  } else {
    strlcpy(address, WiFi.localIP().toString().c_str(), sizeof(address));
  }
  randomText(code, sizeof(code), "0123456789");   // after the radio is on: real randomness
  session[0] = 0;
  wrong = 0;
  closeAsked = false;
  routes();
  server.begin();
  openedAt = millis();
  open = true;
  Serial.printf("settings page open at http://%s/ (%s)\n", address, useAp ? "hotspot" : "home network");
}

void close() {
  if (!open) return;
  open = false;
  session[0] = 0;
  server.stop();
  if (ap) {
    dns.stop();
    WiFi.softAPdisconnect(true);
    ap = false;                                // poll task reconnects
  }
  Serial.println("settings page closed");
}

// From loop(): serve requests, enforce the time limit, restart after a save
void service() {
  if (!open) return;
  if (ap) dns.processNextRequest();
  server.handleClient();
  if (closeAsked) return close();
  if (restartAt && (int32_t)(millis() - restartAt) >= 0) ESP.restart();
  if (!restartAt && !firstSetup && millis() - openedAt > PORTAL_MS) close();
}

}  // namespace portal
