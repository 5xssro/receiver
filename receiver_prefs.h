#ifndef RECEIVER_PREFS_H
#define RECEIVER_PREFS_H

#include <Arduino.h>
#include <Preferences.h>
#include <stdio.h>

struct RxWifiCfg {
  String ap_ssid;
  String ap_password;
  String sta_ssid;
  String sta_password;
};

#define RX_PREFS_NS "rxwifi"

inline void rx_prefs_defaults(RxWifiCfg& c) {
  c.ap_ssid = "receiver";
  c.ap_password = "12345678";
  c.sta_ssid = "";
  c.sta_password = "";
}

inline void rx_prefs_load(RxWifiCfg& c) {
  Preferences p;
  if (!p.begin(RX_PREFS_NS, true)) {
    rx_prefs_defaults(c);
    return;
  }
  c.ap_ssid = p.getString("ap_ssid", "receiver");
  c.ap_password = p.getString("ap_pw", "12345678");
  c.sta_ssid = p.getString("sta_ssid", "");
  c.sta_password = p.getString("sta_pw", "");
  p.end();
  c.ap_ssid.trim();
  c.sta_ssid.trim();
  if (c.ap_ssid.length() == 0) rx_prefs_defaults(c);
}

inline bool rx_prefs_save(const RxWifiCfg& c) {
  Preferences p;
  if (!p.begin(RX_PREFS_NS, false)) return false;
  p.putString("ap_ssid", c.ap_ssid);
  p.putString("ap_pw", c.ap_password);
  p.putString("sta_ssid", c.sta_ssid);
  p.putString("sta_pw", c.sta_password);
  p.end();
  return true;
}

/** MAC vysielača po spárovaní (AA:BB:...), prázdne = nespárované. */
inline String rx_prefs_get_bound_tx_mac() {
  Preferences p;
  if (!p.begin(RX_PREFS_NS, true)) return "";
  String s = p.getString("tx_mac", "");
  p.end();
  return s;
}

inline bool rx_prefs_set_bound_tx_mac(const uint8_t mac[6]) {
  char s[18];
  snprintf(s, sizeof(s), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Preferences p;
  if (!p.begin(RX_PREFS_NS, false)) return false;
  p.putString("tx_mac", String(s));
  p.end();
  return true;
}

inline bool rx_prefs_clear_bound_tx_mac() {
  Preferences p;
  if (!p.begin(RX_PREFS_NS, false)) return false;
  p.remove("tx_mac");
  p.end();
  return true;
}

/** Očakáva MAC v tvare AA:BB:... z Preferences. */
inline bool rx_prefs_bound_tx_equals_mac(const uint8_t mac[6]) {
  String s = rx_prefs_get_bound_tx_mac();
  s.trim();
  if (s.length() < 17 || !mac) return false;
  s.toUpperCase();
  s.replace('-', ':');
  uint8_t b[6];
  int part = 0;
  unsigned val = 0;
  int nhex = 0;
  for (unsigned i = 0; i <= s.length(); i++) {
    char c = i < s.length() ? s[i] : ':';
    if (c == ':') {
      if (nhex < 1 || nhex > 2 || part >= 6) return false;
      b[part++] = (uint8_t)val;
      val = 0;
      nhex = 0;
      continue;
    }
    int d = -1;
    if (c >= '0' && c <= '9') d = c - '0';
    else if (c >= 'A' && c <= 'F') d = 10 + (c - 'A');
    else
      return false;
    val = (val << 4) | (unsigned)d;
    nhex++;
    if (nhex > 2) return false;
  }
  return part == 6 && memcmp(b, mac, 6) == 0;
}

#define RX_FS_STEER_DEF 1500

inline uint16_t rx_prefs_get_failsafe_steer_us() {
  Preferences p;
  if (!p.begin(RX_PREFS_NS, true)) return RX_FS_STEER_DEF;
  uint32_t v = p.getUInt("fs_steer", RX_FS_STEER_DEF);
  p.end();
  if (v < 1000 || v > 2000) return RX_FS_STEER_DEF;
  return (uint16_t)v;
}

inline bool rx_prefs_set_failsafe_steer_us(uint16_t v) {
  if (v < 1000 || v > 2000) return false;
  Preferences p;
  if (!p.begin(RX_PREFS_NS, false)) return false;
  p.putUInt("fs_steer", v);
  p.end();
  return true;
}

#endif