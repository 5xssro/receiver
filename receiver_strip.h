#ifndef RECEIVER_STRIP_H
#define RECEIVER_STRIP_H

/**
 * Ovládanie WS2812/SK6812 cez Adafruit NeoPixel.
 * Arduino Library Manager: „Adafruit NeoPixel“.
 *
 * Dôležité (ESP32-C3 + AsyncWebServer): show() nesmie bežať v obsluhe HTTP —
 * blokuje prerušenia → Task Watchdog reset. Všetko fyzické cez rx_strip_poll() v loop().
 *
 * Poradie LED: NEO_GRB (bežné WS2812). Pri SK6812 RGB skús NEO_RGB.
 */
#include <Adafruit_NeoPixel.h>

#include "receiver_led_prefs.h"
#include "receiver_espnow.h"

static Adafruit_NeoPixel* rx_strip_obj = nullptr;
/** 255 = žiadny aktívny pás (po destroy). */
static uint8_t rx_strip_pin_saved = 255;
static uint8_t rx_strip_num_saved = 0;

static volatile uint8_t rx_strip_need_reinit = 0;
static volatile uint8_t rx_strip_test_armed = 0;
/** 0 = jedna LED podľa indexu; 1 = všetky LED danej základnej skupiny (štýl Farby). */
static volatile uint8_t rx_strip_test_mode = 0;
static volatile uint8_t rx_strip_test_index = 0;

static void rx_strip_destroy() {
  if (rx_strip_obj) {
    rx_strip_obj->clear();
    rx_strip_obj->show();
    yield();
    delete rx_strip_obj;
    rx_strip_obj = nullptr;
  }
  rx_strip_pin_saved = 255;
  rx_strip_num_saved = 0;
}

inline void rx_strip_reinit(const RxLedCfg& c) {
  rx_strip_destroy();
  if (c.count == 0) return;
  uint8_t n = c.count;
  if (n > RX_LED_MAX) n = RX_LED_MAX;
  rx_strip_obj = new Adafruit_NeoPixel(n, (uint8_t)RX_LED_DATA_GPIO, NEO_GRB + NEO_KHZ800);
  if (!rx_strip_obj) return;
  rx_strip_obj->begin();
  rx_strip_obj->setBrightness(255);
  rx_strip_obj->clear();
  rx_strip_obj->show();
  yield();
  rx_strip_pin_saved = (uint8_t)RX_LED_DATA_GPIO;
  rx_strip_num_saved = n;
}

/** Len vyžiada znovuvytvorenie v loop() — bezpečné z HTTP handlera. */
inline void rx_strip_request_reinit() {
  rx_strip_need_reinit = 1;
}

inline void rx_strip_reinit_from_prefs() {
  RxLedCfg c;
  rx_led_prefs_load(c);
  rx_strip_reinit(c);
}

static uint32_t rx_strip_test_deadline_ms = 0;
/** Stav pre rx_strip_poll: musí sa resetovať po LED teste / reinit, inak phase == drawn a blikanie sa „zasekne“. */
static bool rx_strip_poll_prev_link = false;
static uint8_t rx_strip_poll_blink_phase_drawn = 0xff;
/** Posledný okamih, keď bol ešte „má signál“ (RXESP_LINK_TIMEOUT); drží LED v režime bez blikania po krátkych výpadkoch. */
static uint32_t rx_strip_last_sig_ok_ms = 0;

static void rx_strip_run_test_impl(uint8_t mode, uint8_t val) {
  RxLedCfg c;
  rx_led_prefs_load(c);
  if (c.count == 0) return;

  if (!rx_strip_obj || rx_strip_pin_saved != (uint8_t)RX_LED_DATA_GPIO || rx_strip_num_saved != c.count) {
    rx_strip_reinit(c);
  }
  if (!rx_strip_obj) return;

  if (mode == 0) {
    unsigned led_index = val;
    if (led_index >= c.count) return;
    uint8_t fid = c.fn[led_index];
    if (fid >= RX_LED_FN_NUM) fid = 0;
    uint8_t r, g, b;
    rx_led_scaled_rgb(c, fid, &r, &g, &b);
    for (unsigned i = 0; i < rx_strip_num_saved; i++) {
      if (i == led_index)
        rx_strip_obj->setPixelColor((uint16_t)i, r, g, b);
      else
        rx_strip_obj->setPixelColor((uint16_t)i, 0);
    }
  } else {
    uint8_t st = val;
    if (st >= RX_LED_STYLE_NUM) return;
    static const uint8_t CANON_FN[] = {
        RX_LED_FN_PARKING, RX_LED_FN_LOW, RX_LED_FN_HIGH, RX_LED_FN_TURN_L, RX_LED_FN_BRAKE, RX_LED_FN_REAR,
    };
    uint8_t r, g, b;
    rx_led_scaled_rgb(c, CANON_FN[st], &r, &g, &b);
    for (unsigned i = 0; i < rx_strip_num_saved; i++) {
      if (rx_led_fn_to_style(c.fn[i]) == st)
        rx_strip_obj->setPixelColor((uint16_t)i, r, g, b);
      else
        rx_strip_obj->setPixelColor((uint16_t)i, 0);
    }
  }
  rx_strip_obj->show();
  yield();
  rx_strip_test_deadline_ms = millis() + 2000;
}

/** Test jednej fyzickej LED (farba z nastavenia jej funkcie). */
inline void rx_strip_request_test_led(unsigned led_index) {
  rx_strip_test_mode = 0;
  rx_strip_test_index = (uint8_t)led_index;
  rx_strip_test_armed = 1;
}

/** Test všetkých LED, ktoré používajú daný štýl (základná skupina z Farieb). */
inline void rx_strip_request_test_fn(uint8_t style_idx) {
  rx_strip_test_mode = 1;
  rx_strip_test_index = style_idx;
  rx_strip_test_armed = 1;
}

#ifndef RX_STRIP_NOSIG_BLINK_HALF_MS
#define RX_STRIP_NOSIG_BLINK_HALF_MS 85
#endif

/** Po strate raw_link ešte toľko ms neblikať (filtrovanie tresku pri WiFi / ESP-NOW). */
#ifndef RX_STRIP_NOSIG_LED_DEBOUNCE_MS
#define RX_STRIP_NOSIG_LED_DEBOUNCE_MS 500
#endif

inline void rx_strip_poll() {
  if (rx_strip_need_reinit) {
    rx_strip_need_reinit = 0;
    rx_strip_test_armed = 0;
    rx_strip_test_deadline_ms = 0;
    rx_strip_poll_prev_link = false;
    rx_strip_poll_blink_phase_drawn = 0xff;
    rx_strip_last_sig_ok_ms = 0;
    RxLedCfg c;
    rx_led_prefs_load(c);
    rx_strip_reinit(c);
  }
  if (rx_strip_test_armed) {
    rx_strip_test_armed = 0;
    rx_strip_run_test_impl(rx_strip_test_mode, rx_strip_test_index);
  }
  if (rx_strip_test_deadline_ms && (int32_t)(millis() - rx_strip_test_deadline_ms) >= 0) {
    rx_strip_test_deadline_ms = 0;
    rx_strip_poll_blink_phase_drawn = 0xff;
    if (rx_strip_obj) {
      rx_strip_obj->clear();
      rx_strip_obj->show();
      yield();
    }
  }

  if (!rx_strip_obj || rx_strip_num_saved == 0) return;

  bool in_test_vis =
      (rx_strip_test_deadline_ms != 0 && (int32_t)(millis() - rx_strip_test_deadline_ms) < 0);
  if (in_test_vis) return;

  uint16_t st, th;
  bool raw_link = false;
  rxesp_control_snapshot_us(&st, &th, &raw_link, RXESP_LINK_TIMEOUT_MS);

  uint32_t now_ms = millis();
  if (raw_link) rx_strip_last_sig_ok_ms = now_ms;
  uint32_t since_ok = (uint32_t)(now_ms - rx_strip_last_sig_ok_ms);
  bool link_led_ok =
      raw_link || (rx_strip_last_sig_ok_ms != 0 && since_ok < (uint32_t)RX_STRIP_NOSIG_LED_DEBOUNCE_MS);

  if (link_led_ok) {
    if (!rx_strip_poll_prev_link) {
      rx_strip_obj->clear();
      rx_strip_obj->show();
      yield();
      rx_strip_poll_blink_phase_drawn = 0xff;
    }
    rx_strip_poll_prev_link = true;
    return;
  }

  if (rx_strip_poll_prev_link) rx_strip_poll_blink_phase_drawn = 0xff;
  rx_strip_poll_prev_link = false;

  uint8_t phase = (uint8_t)((millis() / (unsigned)RX_STRIP_NOSIG_BLINK_HALF_MS) & 1u);
  if (phase == rx_strip_poll_blink_phase_drawn) return;
  rx_strip_poll_blink_phase_drawn = phase;
  const bool on = (phase != 0);

  RxLedCfg c;
  rx_led_prefs_load(c);
  for (unsigned i = 0; i < rx_strip_num_saved; i++) {
    uint8_t fid = c.fn[i];
    if (fid >= RX_LED_FN_NUM) fid = 0;
    uint8_t r, g, b;
    rx_led_scaled_rgb(c, fid, &r, &g, &b);
    if (!on) r = g = b = 0;
    rx_strip_obj->setPixelColor((uint16_t)i, r, g, b);
  }
  rx_strip_obj->show();
  yield();
}

#endif
