#ifndef RECEIVER_PWM_H
#define RECEIVER_PWM_H

/**
 * Passthrough us na servo (6) a ESC (7). Pred prvym paketom: ESC 1000; po strate: FS riadenie + ESC 1500.
 */
#include <Arduino.h>
#include "receiver_espnow.h"
#include "receiver_prefs.h"

#ifndef RX_PWM_PIN_STEER
#define RX_PWM_PIN_STEER 6
#endif
#ifndef RX_PWM_PIN_THR
#define RX_PWM_PIN_THR 5
#endif

#ifndef RX_PWM_LEDC_RES_BITS
#define RX_PWM_LEDC_RES_BITS 14
#endif

#ifndef RX_BOOT_ESC_US
#define RX_BOOT_ESC_US 1000
#endif

inline void rx_pwm_write_pin_us(uint8_t pin_ch_idx, unsigned pulse_us) {
  if (pulse_us < 800) pulse_us = 800;
  if (pulse_us > 2200) pulse_us = 2200;
  const uint32_t maxd = (1u << RX_PWM_LEDC_RES_BITS) - 1u;
  uint32_t d = (uint32_t)((uint64_t)pulse_us * maxd / 20000u);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWrite(pin_ch_idx == 0 ? RX_PWM_PIN_STEER : RX_PWM_PIN_THR, d);
#else
  ledcWrite(pin_ch_idx, d);
#endif
}

inline void rx_pwm_begin() {
  const uint32_t maxd = (1u << RX_PWM_LEDC_RES_BITS) - 1u;
  uint32_t n1500 = (1500u * maxd) / 20000u;
  uint32_t n1000 = (1000u * maxd) / 20000u;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcAttach(RX_PWM_PIN_STEER, 50, RX_PWM_LEDC_RES_BITS);
  ledcAttach(RX_PWM_PIN_THR, 50, RX_PWM_LEDC_RES_BITS);
  ledcWrite(RX_PWM_PIN_STEER, n1500);
  ledcWrite(RX_PWM_PIN_THR, n1000);
#else
  ledcSetup(0, 50, RX_PWM_LEDC_RES_BITS);
  ledcAttachPin(RX_PWM_PIN_STEER, 0);
  ledcSetup(1, 50, RX_PWM_LEDC_RES_BITS);
  ledcAttachPin(RX_PWM_PIN_THR, 1);
  ledcWrite(0, n1500);
  ledcWrite(1, n1000);
#endif
}

inline void rx_pwm_poll_from_espnow() {
  uint16_t st_u = 1500, th_u = 1500;
  bool link_now = false;
  rxesp_control_snapshot_us(&st_u, &th_u, &link_now, RXESP_LINK_TIMEOUT_MS);

  if (!rxesp_ever_received_control()) {
    rx_pwm_write_pin_us(0, 1500);
    rx_pwm_write_pin_us(1, RX_BOOT_ESC_US);
    return;
  }

  if (!link_now) {
    rx_pwm_write_pin_us(0, rx_prefs_get_failsafe_steer_us());
    rx_pwm_write_pin_us(1, 1500);
    return;
  }

  rx_pwm_write_pin_us(0, st_u);
  rx_pwm_write_pin_us(1, th_u);
}

#endif
