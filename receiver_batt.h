#ifndef RECEIVER_BATT_H
#define RECEIVER_BATT_H

#include <Arduino.h>

/** Delič 100k (horný) / 47k (dolný) na batériu; stred → GPIO. */
#ifndef RX_BATT_ADC_PIN
#define RX_BATT_ADC_PIN 4
#endif
#ifndef RX_BATT_R1_OHM
#define RX_BATT_R1_OHM 100000ul
#endif
#ifndef RX_BATT_R2_OHM
#define RX_BATT_R2_OHM 47000ul
#endif

inline uint16_t rx_batt_read_mv() {
  analogReadResolution(12);
  analogSetPinAttenuation(RX_BATT_ADC_PIN, ADC_11db);
  uint32_t sum = 0;
  const int n = 8;
  for (int i = 0; i < n; i++) sum += (uint32_t)analogReadMilliVolts(RX_BATT_ADC_PIN);
  uint32_t at_pin_mv = sum / (uint32_t)n;
  uint64_t scaled = (uint64_t)at_pin_mv * (RX_BATT_R1_OHM + RX_BATT_R2_OHM) / RX_BATT_R2_OHM;
  if (scaled > 65535) scaled = 65535;
  return (uint16_t)scaled;
}

inline uint16_t rx_batt_read_mv_cached() {
  static uint32_t last_ms = 0;
  static uint16_t cached = 0;
  uint32_t now = millis();
  if (last_ms == 0 || (now - last_ms) >= 250) {
    cached = rx_batt_read_mv();
    last_ms = now;
  }
  return cached;
}

#endif
