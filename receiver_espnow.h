#ifndef RECEIVER_ESPNOW_H
#define RECEIVER_ESPNOW_H

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <string.h>
#include <stdio.h>

#include "receiver_prefs.h"
#include "receiver_batt.h"
#include "receiver_rssi_sniffer.h"

extern RxWifiCfg rx_cfg;

static const uint8_t RXESP_MAGIC[4] = {'T', 'X', 'E', 'N'};
enum {
  RXESP_DISCOVER = 1,
  RXESP_ANNOUNCE = 2,
  RXESP_PAIR_BIND = 4,
  RXESP_CONTROL = 8,
  RXESP_TELEM = 16,
};

struct __attribute__((packed)) RxEspPacket {
  uint8_t magic[4];
  uint8_t type;
  uint8_t pad[3];
};

struct __attribute__((packed)) RxEspControlPkt {
  uint8_t magic[4];
  uint8_t type;
  uint8_t pad[3];
  uint16_t steering_us;
  uint16_t throttle_us;
};

/** ANNOUNCE: pevná dĺžka 45 B (ssid max 32 v poli). Za ap_name: batéria + 5 úrovní signálu. */
struct __attribute__((packed)) RxEspAnnouncePkt {
  uint8_t magic[4];
  uint8_t type;
  uint8_t pad[3];
  uint8_t ap_name_len;
  char ap_name[32];
  uint16_t batt_mv;
  uint8_t sig_level;
  uint8_t _pad_tail;
};

struct __attribute__((packed)) RxEspTelemPkt {
  uint8_t magic[4];
  uint8_t type;
  uint8_t pad[3];
  uint16_t batt_mv;
  uint8_t sig_level;
  uint8_t _pad_tail;
};

static volatile unsigned long rxesp_last_disc_ms;
static uint8_t rxesp_last_from[6];
static volatile uint32_t rxesp_discover_count;

/** Strata CONTROL paketu: po tejto dobe failsafe PWM, blikanie LED a link_ok=false (ms). */
#ifndef RXESP_LINK_TIMEOUT_MS
#define RXESP_LINK_TIMEOUT_MS 3000
#endif

static volatile uint16_t rxesp_ctrl_steer = 1500;
static volatile uint16_t rxesp_ctrl_thr = 1500;
static volatile uint32_t rxesp_ctrl_ms;
static volatile bool rxesp_have_seen_control;

inline void rxesp_format_mac(const uint8_t m[6], char out[18]) {
  snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

inline void rxesp_control_snapshot_us(uint16_t* steering_us, uint16_t* throttle_us, bool* valid, uint32_t timeout_ms) {
  if (steering_us) *steering_us = rxesp_ctrl_steer;
  if (throttle_us) *throttle_us = rxesp_ctrl_thr;
  if (valid) {
    uint32_t now = millis();
    uint32_t t = rxesp_ctrl_ms;
    if (t == 0)
      *valid = false;
    else
      *valid = (now - t) < timeout_ms;
  }
}

inline bool rxesp_ever_received_control() {
  return rxesp_have_seen_control;
}

inline uint32_t rxesp_control_last_ms() {
  return rxesp_ctrl_ms;
}

inline void rxesp_last_disc_info(char out_mac[18], unsigned long* when_ms, uint32_t* hits) {
  if (out_mac) {
    uint8_t c[6];
    memcpy(c, rxesp_last_from, 6);
    rxesp_format_mac(c, out_mac);
  }
  if (when_ms) *when_ms = rxesp_last_disc_ms;
  if (hits) *hits = rxesp_discover_count;
}

static bool rxesp_add_peer_tx(const uint8_t* mac) {
  if (esp_now_is_peer_exist(mac)) return true;
  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = 0;
  peer.encrypt = false;
  peer.ifidx = (WiFi.status() == WL_CONNECTED) ? WIFI_IF_STA : WIFI_IF_AP;
  esp_err_t e = esp_now_add_peer(&peer);
  if (e == ESP_OK) return true;
  peer.ifidx = (peer.ifidx == WIFI_IF_STA) ? WIFI_IF_AP : WIFI_IF_STA;
  return esp_now_add_peer(&peer) == ESP_OK;
}

static void rxesp_fill_telemetry(uint16_t* batt_mv, uint8_t* sig_level, const uint8_t sender_mac[6]) {
  *batt_mv = rx_batt_read_mv_cached();
  uint8_t s = rxwifi_sig_level_for_sender(sender_mac);
  if (s > 4) s = 4;
  *sig_level = s;
}

static void rxesp_send_telem(const uint8_t* mac) {
  if (!mac) return;
  uint16_t bm;
  uint8_t sg;
  rxesp_fill_telemetry(&bm, &sg, mac);
  RxEspTelemPkt t{};
  memcpy(t.magic, RXESP_MAGIC, 4);
  t.type = RXESP_TELEM;
  t.pad[0] = t.pad[1] = t.pad[2] = 0;
  t.batt_mv = bm;
  t.sig_level = sg;
  t._pad_tail = 0;
  esp_now_send(mac, reinterpret_cast<const uint8_t*>(&t), sizeof(t));
}

static void rxesp_on_recv(const uint8_t* mac, const uint8_t* data, int len) {
  if (!mac || !data || len < (int)sizeof(RxEspPacket)) return;
  RxEspPacket p;
  memcpy(&p, data, sizeof(p));
  if (memcmp(p.magic, RXESP_MAGIC, 4) != 0) return;

  if (p.type == RXESP_CONTROL) {
    if (len < (int)sizeof(RxEspControlPkt)) return;
    if (!rx_prefs_bound_tx_equals_mac(mac)) return;
    RxEspControlPkt c{};
    memcpy(&c, data, sizeof(c));
    if (c.steering_us < 800 || c.steering_us > 2200 || c.throttle_us < 800 || c.throttle_us > 2200) return;
    rxesp_ctrl_steer = c.steering_us;
    rxesp_ctrl_thr = c.throttle_us;
    rxesp_ctrl_ms = millis();
    rxesp_have_seen_control = true;
    (void)rxesp_add_peer_tx(mac);
    rxesp_send_telem(mac);
    return;
  }

  if (p.type == RXESP_PAIR_BIND) {
    if (rx_prefs_set_bound_tx_mac(mac)) {
      char ms[18];
      rxesp_format_mac(mac, ms);
      Serial.printf("RX: sparovanie — ulozeny vysielac %s\n", ms);
    }
    return;
  }

  if (p.type != RXESP_DISCOVER) return;

  rxesp_discover_count++;
  memcpy(rxesp_last_from, mac, 6);
  rxesp_last_disc_ms = millis();

  if (!rxesp_add_peer_tx(mac)) return;

  RxEspAnnouncePkt a{};
  memcpy(a.magic, RXESP_MAGIC, 4);
  a.type = RXESP_ANNOUNCE;
  a.pad[0] = a.pad[1] = a.pad[2] = 0;
  String apn = rx_cfg.ap_ssid;
  if (apn.length() > 32) apn = apn.substring(0, 32);
  a.ap_name_len = (uint8_t)apn.length();
  memset(a.ap_name, 0, sizeof(a.ap_name));
  if (a.ap_name_len) memcpy(a.ap_name, apn.c_str(), a.ap_name_len);

  rxesp_fill_telemetry(&a.batt_mv, &a.sig_level, mac);
  a._pad_tail = 0;

  esp_now_send(mac, reinterpret_cast<const uint8_t*>(&a), sizeof(a));
}

static bool rxesp_inited = false;

inline bool rx_espnow_begin() {
  if (rxesp_inited) return true;
  if (esp_now_init() != ESP_OK) {
    Serial.println(F("RX ESP-NOW: esp_now_init zlyhalo"));
    return false;
  }
  esp_now_register_recv_cb(rxesp_on_recv);
  rxesp_inited = true;
  Serial.println(F("RX ESP-NOW: prijimac (DISCOVER/ANNOUNCE+telem, PAIR_BIND, CONTROL+TELEM)"));
  return true;
}

/** Po WiFi.mode / softAP — promiskuitný odpočet RSSI pre 5 úrovní signálu. */
inline void rx_espnow_after_wifi_started() {
  rxwifi_rssi_sniffer_begin();
}

#endif
