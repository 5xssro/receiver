#ifndef RECEIVER_RSSI_SNIFFER_H
#define RECEIVER_RSSI_SNIFFER_H

#include <Arduino.h>
#include <esp_wifi.h>
#include "esp_wifi_types.h"
#include <string.h>

static int8_t rxwifi_last_esprssi = -127;
static uint8_t rxwifi_last_esp_ta[6];

static void rxwifi_promisc_cb(void* buf, wifi_promiscuous_pkt_type_t type) {
  if (!buf) return;
  if (type != WIFI_PKT_MGMT) return;
  wifi_promiscuous_pkt_t* pkt = (wifi_promiscuous_pkt_t*)buf;
  uint16_t sl = pkt->rx_ctrl.sig_len;
  if (sl < 28 || sl > 2000) return;
  const uint8_t* pl = pkt->payload;
  if (!pl) return;
  uint16_t fc = (uint16_t)pl[0] | ((uint16_t)pl[1] << 8);
  if ((fc & 0x0Cu) != 0) return;
  if (((fc >> 4) & 0xfu) != 0xdu) return;
  if (sl < 14) return;
  const uint8_t* ta = pl + 10;
  int8_t rssi = (int8_t)pkt->rx_ctrl.rssi;
  const int hi = (int)sl - 4;
  for (int i = 24; i <= hi; i++) {
    if (pl[i] == 'T' && pl[i + 1] == 'X' && pl[i + 2] == 'E' && pl[i + 3] == 'N') {
      memcpy(rxwifi_last_esp_ta, ta, 6);
      rxwifi_last_esprssi = rssi;
      return;
    }
  }
}

inline uint8_t rxwifi_rssi_to_level(int8_t rssi) {
  if (rssi <= -90) return 0;
  if (rssi <= -82) return 1;
  if (rssi <= -74) return 2;
  if (rssi <= -65) return 3;
  return 4;
}

inline void rxwifi_rssi_sniffer_begin() {
  wifi_promiscuous_filter_t f;
  f.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
  esp_wifi_set_promiscuous_filter(&f);
  esp_wifi_set_promiscuous_rx_cb(&rxwifi_promisc_cb);
  esp_wifi_set_promiscuous(true);
}

/** Úroveň 0–4 podľa RSSI posledného MGMT rámca s TXEN od vysielača `mac`. */
inline uint8_t rxwifi_sig_level_for_sender(const uint8_t mac[6]) {
  if (!mac) return 0;
  if (memcmp(mac, rxwifi_last_esp_ta, 6) != 0) return 2;
  return rxwifi_rssi_to_level(rxwifi_last_esprssi);
}

#endif
