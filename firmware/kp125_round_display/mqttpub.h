// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 12113775 Canada Inc.
//
// Optional: publish each plug's readings to your own MQTT broker over TLS. Built only when the
// git-ignored mqtt_secrets.h exists (copy mqtt_secrets.example.h). Needs the PubSubClient library.
//   home/power/<plug>/state          {"online":true,"w":..,"v":..,"a":..,"today_kwh":..,"month_kwh":..}
//   home/power/display/availability  online | offline (retained)
#pragma once
#include <NetworkClientSecure.h>
#include <PubSubClient.h>
#include "mqtt_secrets.h"

namespace mqttpub {

const uint32_t PUBLISH_MS = 60000, RETRY_MS = 30000;
const uint16_t PORT = 8883;
const char* AVAILABILITY = "home/power/display/availability";

NetworkClientSecure tls;
PubSubClient client(tls);

// plug name -> one topic level: letters and digits, everything else becomes '-'
void topicFor(const char* name, char* out, size_t n) {
  char slug[sizeof(PlugCfg::name)];
  size_t i = 0;
  for (; name[i] && i < sizeof(slug) - 1; i++) slug[i] = isalnum((uint8_t)name[i]) ? tolower((uint8_t)name[i]) : '-';
  slug[i] = 0;
  snprintf(out, n, "home/power/%s/state", slug);
}

bool connectBroker() {
  IPAddress ip;
  if (!ip.fromString(MQTT_HOST) && !WiFi.hostByName(MQTT_HOST, ip)) return false;
  // connect by address, check the certificate against MQTT_TLS_NAME
  tls.setHandshakeTimeout(10);
  if (!tls.connect(ip, PORT, MQTT_TLS_NAME, MQTT_CA, nullptr, nullptr)) return false;
  char id[24];
  snprintf(id, sizeof(id), "kp125-%06llx", ESP.getEfuseMac() >> 24);
  client.setServer(ip, PORT);
  if (!client.connect(id, MQTT_USER, MQTT_PASS, AVAILABILITY, 1, true, "offline")) { tls.stop(); return false; }
  client.publish(AVAILABILITY, "online", true);
  return true;
}

void publishPlug(size_t i) {
  Reading r;
  portENTER_CRITICAL(&readMux);
  r = readings[i];
  portEXIT_CRITICAL(&readMux);
  if (!r.seen) return;                          // not polled yet
  JsonDocument doc;
  doc["online"] = r.online;
  if (r.online) {
    doc["w"] = serialized(String(r.w, 1));
    doc["v"] = serialized(String(r.v, 1));
    doc["a"] = serialized(String(r.a, 3));
    if (!isnan(r.todayKwh)) doc["today_kwh"] = serialized(String(r.todayKwh, 3));
    if (!isnan(r.monthKwh)) doc["month_kwh"] = serialized(String(r.monthKwh, 3));
  }
  char topic[48], body[160];
  topicFor(PLUGS[i].name, topic, sizeof(topic));
  serializeJson(doc, body, sizeof(body));
  client.publish(topic, body);
}

void task(void*) {
  uint32_t lastPublish = 0, lastTry = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(500));
    if (WiFi.status() != WL_CONNECTED || !tpap::clockReady()) continue;   // TLS checks the certificate dates
    if (!client.connected()) {
      if (lastTry && millis() - lastTry < RETRY_MS) continue;
      lastTry = millis();
      tls.stop();
      if (!connectBroker()) {
        char why[100] = "";
        int code = tls.lastError(why, sizeof(why));
        Serial.printf("mqtt: connect failed (state %d, tls %d %s), display %s gateway %s, free %u\n", client.state(), code, why,
                      WiFi.localIP().toString().c_str(), WiFi.gatewayIP().toString().c_str(), ESP.getFreeHeap());
        continue;
      }
      Serial.println("mqtt: connected");
      lastPublish = 0;
    }
    client.loop();
    if (lastPublish == 0 || millis() - lastPublish >= PUBLISH_MS) {
      lastPublish = millis();
      for (size_t i = 0; i < N_PLUGS; i++) publishPlug(i);
    }
  }
}

}  // namespace mqttpub
