// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 12113775 Canada Inc.
// Optional: copy to mqtt_secrets.h (git-ignored) to publish the plug readings to your MQTT broker.
#pragma once

#define MQTT_HOST     "192.168.1.10"      // broker address
#define MQTT_TLS_NAME "mqtt.example.lan"  // a name on the broker's certificate
#define MQTT_USER     "kp125"
#define MQTT_PASS     "your-mqtt-password"
// the certificate authority that signed the broker's certificate (public, not a secret)
static const char MQTT_CA[] = R"EOF(
-----BEGIN CERTIFICATE-----
...
-----END CERTIFICATE-----
)EOF";
