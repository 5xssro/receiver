/**
 * ESP32 prijímač — SoftAP (predvolene receiver / 12345678), voliteľná domáca WiFi (STA),
 * ESP-NOW odpovede na DISCOVER (rovnaký protokol ako vysielač). Sieťové údaje: Preferences (flash).
 *
 * Knižnice: ESPAsyncWebServer (+ závislosti), WiFi, Adafruit NeoPixel (WS2812).
 * Doska: rovnaká ako vysielač (napr. ESP32-S3) alebo uprav v Arduino IDE.
 *
 * LED pás: GPIO je RX_LED_DATA_GPIO v receiver_led_prefs.h (alebo sem daj
 *   #define RX_LED_DATA_GPIO cislo
 *   pred #include "receiver_prefs.h").
 */
#include "receiver_prefs.h"

RxWifiCfg rx_cfg;

#include "receiver_espnow.h"
#include "receiver_strip.h"
#include "receiver_pwm.h"
#include <ESPAsyncWebServer.h>
#include "receiver_www.h"

volatile int rx_ota_github_pending = -1;

static void rx_apply_wifi(const RxWifiCfg& c) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  WiFi.setHostname("receiver");

  if (c.ap_password.length() > 0 && c.ap_password.length() < 8) {
    Serial.println(F("RX: AP heslo ma pod 8 znakov — softAP moze zlyhat."));
  }

  Serial.print(F("RX: spustam softAP "));
  Serial.println(c.ap_ssid.c_str());
  if (!WiFi.softAP(c.ap_ssid.c_str(), c.ap_password.length() ? c.ap_password.c_str() : nullptr)) {
    Serial.println(F("RX: softAP zlyhalo"));
  } else {
    Serial.print(F("RX: AP IP "));
    Serial.println(WiFi.softAPIP());
  }

  if (c.sta_ssid.length() > 0) {
    Serial.print(F("RX: STA na "));
    Serial.println(c.sta_ssid.c_str());
    WiFi.begin(c.sta_ssid.c_str(), c.sta_password.length() ? c.sta_password.c_str() : nullptr);
    int n = 0;
    while (WiFi.status() != WL_CONNECTED && n < 50) {
      delay(200);
      Serial.print('.');
      n++;
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print(F("RX: STA IP "));
      Serial.println(WiFi.localIP());
    } else {
      Serial.printf("RX: STA stav %d\n", (int)WiFi.status());
    }
  } else {
    Serial.println(F("RX: STA vypnute (prazdny sta_ssid)"));
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("--- receiver start ---"));

  rx_prefs_load(rx_cfg);
  rx_apply_wifi(rx_cfg);
  delay(400);

  if (!rx_espnow_begin()) Serial.println(F("RX varovanie: ESP-NOW nebezi"));
  rx_espnow_after_wifi_started();

  rx_pwm_begin();

  rx_strip_request_reinit();

  rx_www_begin();
  Serial.println(F("HTTP: / -> /config/serva , /config/wifi , /config/firmware (port 80)"));
}

void loop() {
  rx_ota_github_poll();
  rx_strip_poll();
  rx_pwm_poll_from_espnow();
}
