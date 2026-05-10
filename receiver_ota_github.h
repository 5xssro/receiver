#ifndef RECEIVER_OTA_GITHUB_H
#define RECEIVER_OTA_GITHUB_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFiClientSecure.h>

#include "receiver_ota_urls.h"

/** -1 = nič, 0 = stabilná URL, 1 = testovacia URL (nastaví www handler). */
extern volatile int rx_ota_github_pending;

inline bool rx_ota_install_from_https_url(const char* url) {
  if (!url || !*url) return false;
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("RX OTA: potrebne STA (internet)"));
    return false;
  }

  WiFiClientSecure cli;
  cli.setTimeout(20000);
  cli.setInsecure();

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(20000);

  if (!http.begin(cli, url)) {
    Serial.println(F("RX OTA: http.begin zlyhalo"));
    return false;
  }

  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("RX OTA: HTTP kod %d\n", code);
    http.end();
    return false;
  }

  int len = http.getSize();
  if (!Update.begin(len > 0 ? (size_t)len : UPDATE_SIZE_UNKNOWN)) {
    Update.printError(Serial);
    http.end();
    return false;
  }

  WiFiClient* stream = http.getStreamPtr();
  uint8_t buf[1024];
  size_t written = 0;
  uint32_t t0 = millis();

  while (http.connected() && (len > 0 || len == -1)) {
    if ((millis() - t0) > 180000u) {
      Serial.println(F("RX OTA: timeout"));
      Update.abort();
      http.end();
      return false;
    }
    size_t av = stream->available();
    if (av) {
      size_t chunk = av > sizeof(buf) ? sizeof(buf) : av;
      int r = stream->readBytes(buf, chunk);
      if (r > 0) {
        if (Update.write(buf, (size_t)r) != (size_t)r) {
          Serial.println(F("RX OTA: write skrateny"));
          Update.abort();
          http.end();
          return false;
        }
        written += (size_t)r;
        if (len > 0 && (int)written >= len) break;
      }
    } else {
      if (len > 0 && (int)written >= len) break;
      if (!http.connected() && !stream->available()) {
        if (len == -1) break;
        delay(10);
        if (!http.connected() && !stream->available()) break;
      }
      delay(2);
    }
    yield();
  }

  http.end();

  if (!Update.end(true)) {
    Update.printError(Serial);
    return false;
  }

  Serial.printf("RX OTA: OK, %u B\n", (unsigned)written);
  return true;
}

/** Zavolaj z loop() — nesmie bežať v obsluhe HTTP (WDT). */
inline void rx_ota_github_poll() {
  int ch = rx_ota_github_pending;
  if (ch < 0) return;
  rx_ota_github_pending = -1;

  const char* url = (ch == 0) ? RX_OTA_URL_STABLE : RX_OTA_URL_TEST;
  Serial.printf("RX OTA GitHub: kanal %d\n", ch);

  if (rx_ota_install_from_https_url(url)) {
    delay(500);
    ESP.restart();
  }
}

#endif
