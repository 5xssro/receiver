#ifndef RECEIVER_LED_PREFS_H
#define RECEIVER_LED_PREFS_H

#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include <stdio.h>

/** Maximálny počet LED na WS2812/SK6812 (RGB 3535). */
#define RX_LED_MAX 64

/**
 * GPIO pre dátový signál LED pásu (WS2812 atď.) — napevno v kóde.
 * Uprav podľa zapojenia / dosky (LOLIN C3 Mini: často voľné IO, napr. 7 alebo 8).
 * Môžeš prepísať pred #include "receiver_led_prefs.h" v receiver.ino.
 */
#ifndef RX_LED_DATA_GPIO
#define RX_LED_DATA_GPIO 7
#endif

#define RX_LED_PREFS_NS "rxled"

/**
 * ID funkcie LED — poradie = UI aj mapovanie do flash.
 * Uložený reťazec pre ESP-NOW je v rx_led_fn_tokens[id].
 */
enum RxLedFnId : uint8_t {
  RX_LED_FN_PARKING = 0,
  RX_LED_FN_LOW = 1,
  RX_LED_FN_HIGH = 2,
  RX_LED_FN_PARK_LOW = 3,
  RX_LED_FN_PARK_LOW_HIGH = 4,
  RX_LED_FN_TURN_L = 5,
  RX_LED_FN_TURN_R = 6,
  RX_LED_FN_BRAKE = 7,
  RX_LED_FN_REAR = 8,
  RX_LED_FN_BRAKE_REAR = 9,
  RX_LED_FN_NUM = 10,
};

/** Základné vizuálne skupiny (záložka Farby). Zložené funkcie mapujú na tieto štýly. */
enum RxLedStyleId : uint8_t {
  RX_LED_STYLE_PARKING = 0,
  RX_LED_STYLE_LOW = 1,
  RX_LED_STYLE_HIGH = 2,
  RX_LED_STYLE_TURN = 3,
  RX_LED_STYLE_BRAKE = 4,
  RX_LED_STYLE_REAR = 5,
  RX_LED_STYLE_NUM = 6,
};

struct RxLedCfg {
  uint8_t count;
  uint8_t fn[RX_LED_MAX];
  /** Farba a jas len pre základné skupiny; smerovky obe z RX_LED_STYLE_TURN. */
  uint8_t style_rgb[RX_LED_STYLE_NUM][3];
  uint8_t style_bri[RX_LED_STYLE_NUM];
};

/** Mapovanie priradenia LED (vrátane zložených módov) na index štýlu pre farbu. */
inline uint8_t rx_led_fn_to_style(uint8_t fn_id) {
  if (fn_id >= RX_LED_FN_NUM) return RX_LED_STYLE_PARKING;
  static const uint8_t MAP[RX_LED_FN_NUM] = {
      RX_LED_STYLE_PARKING, /* PARKING */
      RX_LED_STYLE_LOW,     /* LOW */
      RX_LED_STYLE_HIGH,    /* HIGH */
      RX_LED_STYLE_PARKING, /* PARK_LOW → parkovanie */
      RX_LED_STYLE_PARKING, /* PARK_LOW_HIGH */
      RX_LED_STYLE_TURN,    /* TURN_L */
      RX_LED_STYLE_TURN,    /* TURN_R */
      RX_LED_STYLE_BRAKE,   /* BRAKE */
      RX_LED_STYLE_REAR,    /* REAR */
      RX_LED_STYLE_BRAKE,   /* BRAKE_REAR → brzda */
  };
  return MAP[fn_id];
}

inline const char* rx_led_style_label(uint8_t s) {
  static const char* const L[RX_LED_STYLE_NUM] = {
      "Parkovacie svetlá",
      "Stretávacie svetlá",
      "Diaľkové svetlá",
      "Smerovky (spoločné)",
      "Brzdové svetlo",
      "Zadné svetlo",
  };
  return (s < RX_LED_STYLE_NUM) ? L[s] : L[0];
}

/** Slovenský názov v UI (pred „zátvorkou“). */
inline const char* rx_led_fn_label(uint8_t i) {
  static const char* const L[RX_LED_FN_NUM] = {
    "Parkovacie svetlá",
    "Stretávacie svetlá",
    "Diaľkové svetlá",
    "Parkovacie a stretávacie svetlá",
    "Parkovacie, stretávacie a diaľkové svetlá",
    "Smerovka ľavá",
    "Smerovka pravá",
    "Brzdové svetlo",
    "Zadné svetlo",
    "Brzdové a zadné svetlo",
  };
  return (i < RX_LED_FN_NUM) ? L[i] : L[0];
}

/** Tokeny uložené v konfigurácii / očakávané v ESP-NOW správach. */
inline const char* rx_led_fn_tokens(uint8_t i) {
  static const char* const T[RX_LED_FN_NUM] = {
    "PARKING_LIGHT",
    "LOW_BEAM",
    "HIGH_BEAM",
    "PARKING_LIGHT,LOW_BEAM",
    "PARKING_LIGHT,LOW_BEAM,HIGH_BEAM",
    "TURN_LEFT",
    "TURN_RIGHT",
    "BRAKE_LIGHT",
    "REAR_LIGHT",
    "BRAKE_LIGHT,REAR_LIGHT",
  };
  return (i < RX_LED_FN_NUM) ? T[i] : T[0];
}

inline void rx_led_prefs_defaults(RxLedCfg& c) {
  memset(&c, 0, sizeof(c));
  c.count = 0;
  for (int i = 0; i < RX_LED_MAX; i++) c.fn[i] = RX_LED_FN_PARKING;
  static const uint8_t ST_DEF[RX_LED_STYLE_NUM][3] = {
      {245, 230, 211}, {255, 234, 0}, {255, 255, 255}, {255, 128, 0}, {255, 0, 0}, {180, 0, 0},
  };
  for (int i = 0; i < RX_LED_STYLE_NUM; i++) {
    c.style_rgb[i][0] = ST_DEF[i][0];
    c.style_rgb[i][1] = ST_DEF[i][1];
    c.style_rgb[i][2] = ST_DEF[i][2];
    c.style_bri[i] = 100;
  }
}

/** RGB po aplikovaní jasu; `fn_id` je RxLedFnId (mapuje sa na štýl). */
inline void rx_led_scaled_rgb(const RxLedCfg& c, uint8_t fn_id, uint8_t* r, uint8_t* g, uint8_t* b) {
  uint8_t st = rx_led_fn_to_style(fn_id);
  uint8_t br = c.style_bri[st];
  if (br > 100) br = 100;
  *r = (uint8_t)((uint32_t)c.style_rgb[st][0] * br / 100u);
  *g = (uint8_t)((uint32_t)c.style_rgb[st][1] * br / 100u);
  *b = (uint8_t)((uint32_t)c.style_rgb[st][2] * br / 100u);
}

inline bool rx_led_prefs_load(RxLedCfg& c) {
  rx_led_prefs_defaults(c);
  Preferences p;
  if (!p.begin(RX_LED_PREFS_NS, true)) return true;

  int n = (int)p.getUChar("n", 0);
  if (n > RX_LED_MAX) n = RX_LED_MAX;
  if (n < 0) n = 0;
  c.count = (uint8_t)n;

  size_t got_fn = p.getBytesLength("fn");
  if (got_fn >= sizeof(c.fn)) p.getBytes("fn", c.fn, sizeof(c.fn));

  size_t got_srgb = p.getBytesLength("srgb");
  size_t got_sbri = p.getBytesLength("sbri");
  if (got_srgb >= sizeof(c.style_rgb) && got_sbri >= sizeof(c.style_bri)) {
    p.getBytes("srgb", c.style_rgb, sizeof(c.style_rgb));
    p.getBytes("sbri", c.style_bri, sizeof(c.style_bri));
  } else if (p.getBytesLength("frgb") >= (size_t)(RX_LED_FN_NUM * 3) &&
             p.getBytesLength("fbri") >= (size_t)RX_LED_FN_NUM) {
    uint8_t leg_fn_rgb[RX_LED_FN_NUM][3];
    uint8_t leg_fn_bri[RX_LED_FN_NUM];
    p.getBytes("frgb", leg_fn_rgb, sizeof(leg_fn_rgb));
    p.getBytes("fbri", leg_fn_bri, sizeof(leg_fn_bri));
    memcpy(c.style_rgb[RX_LED_STYLE_PARKING], leg_fn_rgb[RX_LED_FN_PARKING], 3);
    c.style_bri[RX_LED_STYLE_PARKING] = leg_fn_bri[RX_LED_FN_PARKING] > 100 ? 100 : leg_fn_bri[RX_LED_FN_PARKING];
    memcpy(c.style_rgb[RX_LED_STYLE_LOW], leg_fn_rgb[RX_LED_FN_LOW], 3);
    c.style_bri[RX_LED_STYLE_LOW] = leg_fn_bri[RX_LED_FN_LOW] > 100 ? 100 : leg_fn_bri[RX_LED_FN_LOW];
    memcpy(c.style_rgb[RX_LED_STYLE_HIGH], leg_fn_rgb[RX_LED_FN_HIGH], 3);
    c.style_bri[RX_LED_STYLE_HIGH] = leg_fn_bri[RX_LED_FN_HIGH] > 100 ? 100 : leg_fn_bri[RX_LED_FN_HIGH];
    memcpy(c.style_rgb[RX_LED_STYLE_TURN], leg_fn_rgb[RX_LED_FN_TURN_L], 3);
    c.style_bri[RX_LED_STYLE_TURN] = leg_fn_bri[RX_LED_FN_TURN_L] > 100 ? 100 : leg_fn_bri[RX_LED_FN_TURN_L];
    memcpy(c.style_rgb[RX_LED_STYLE_BRAKE], leg_fn_rgb[RX_LED_FN_BRAKE], 3);
    c.style_bri[RX_LED_STYLE_BRAKE] = leg_fn_bri[RX_LED_FN_BRAKE] > 100 ? 100 : leg_fn_bri[RX_LED_FN_BRAKE];
    memcpy(c.style_rgb[RX_LED_STYLE_REAR], leg_fn_rgb[RX_LED_FN_REAR], 3);
    c.style_bri[RX_LED_STYLE_REAR] = leg_fn_bri[RX_LED_FN_REAR] > 100 ? 100 : leg_fn_bri[RX_LED_FN_REAR];
  } else {
    uint8_t leg_rgb[RX_LED_MAX][3];
    uint8_t leg_bri[RX_LED_MAX];
    memset(leg_rgb, 0, sizeof(leg_rgb));
    for (int i = 0; i < RX_LED_MAX; i++) leg_bri[i] = 100;
    size_t got_leg_rgb = p.getBytesLength("rgb");
    size_t got_leg_bri = p.getBytesLength("bri");
    if (got_leg_rgb >= sizeof(leg_rgb) && got_leg_bri >= sizeof(leg_bri)) {
      p.getBytes("rgb", leg_rgb, sizeof(leg_rgb));
      p.getBytes("bri", leg_bri, sizeof(leg_bri));
      for (int i = 0; i < (int)c.count && i < RX_LED_MAX; i++) {
        uint8_t fid = c.fn[i];
        if (fid < RX_LED_FN_NUM) {
          uint8_t st = rx_led_fn_to_style(fid);
          memcpy(c.style_rgb[st], leg_rgb[i], 3);
          int lb = leg_bri[i];
          if (lb < 0) lb = 0;
          if (lb > 100) lb = 100;
          c.style_bri[st] = (uint8_t)lb;
        }
      }
    }
  }

  p.end();

  for (int i = c.count; i < RX_LED_MAX; i++) c.fn[i] = RX_LED_FN_PARKING;
  for (int i = 0; i < (int)c.count; i++) {
    if (c.fn[i] >= RX_LED_FN_NUM) c.fn[i] = RX_LED_FN_PARKING;
  }
  for (int i = 0; i < RX_LED_STYLE_NUM; i++) {
    if (c.style_bri[i] > 100) c.style_bri[i] = 100;
  }
  return true;
}

inline bool rx_led_prefs_save(const RxLedCfg& c) {
  Preferences p;
  if (!p.begin(RX_LED_PREFS_NS, false)) return false;
  uint8_t n = c.count;
  if (n > RX_LED_MAX) n = RX_LED_MAX;
  p.putUChar("n", n);
  p.putBytes("fn", c.fn, sizeof(c.fn));
  p.putBytes("srgb", c.style_rgb, sizeof(c.style_rgb));
  p.putBytes("sbri", c.style_bri, sizeof(c.style_bri));
  p.remove("frgb");
  p.remove("fbri");
  p.remove("rgb");
  p.remove("bri");
  p.end();
  return true;
}

inline bool rx_led_parse_hex6(const String& h, uint8_t out[3]) {
  if (h.length() != 6) return false;
  char buf[7];
  for (int i = 0; i < 6; i++) {
    char c = h[i];
    if (c >= 'a' && c <= 'f') c = (char)(c - 'a' + 'A');
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return false;
    buf[i] = c;
  }
  buf[6] = 0;
  unsigned long v = strtoul(buf, nullptr, 16);
  out[0] = (uint8_t)((v >> 16) & 0xff);
  out[1] = (uint8_t)((v >> 8) & 0xff);
  out[2] = (uint8_t)(v & 0xff);
  return true;
}

#endif
