#ifndef RECEIVER_WWW_H
#define RECEIVER_WWW_H

#include <Arduino.h>
#include <WiFi.h>
#include <Update.h>
#include <ESPAsyncWebServer.h>
#include <cstring>
#include <cstdio>
#include "build_info.h"
#include "receiver_prefs.h"
#include "receiver_pwm.h"
#include "receiver_batt.h"
#include "receiver_led_prefs.h"
#include "receiver_strip.h"
#include "receiver_ota_github.h"

extern RxWifiCfg rx_cfg;

AsyncWebServer rx_server(80);

static String rx_www_jsonStringAttr(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\\' || c == '"') o += '\\';
    o += c;
  }
  return o;
}

static String rx_www_htmlEscape(const String& s) {
  String o;
  o.reserve(s.length() * 2);
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    switch (c) {
      case '&': o += "&amp;"; break;
      case '<': o += "&lt;"; break;
      case '>': o += "&gt;"; break;
      case '"': o += "&quot;"; break;
      default: o += c; break;
    }
  }
  return o;
}

static void rx_www_sendRedirect(AsyncWebServerRequest* request, const String& url) {
  AsyncWebServerResponse* resp = request->beginResponse(302);
  resp->addHeader("Location", url);
  request->send(resp);
}

static void rx_www_emit_head(String& html, const char* title) {
  html += F("<!DOCTYPE html><html lang=\"sk\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>");
  html += String(title);
  html += F("</title><style>");
  html += F(":root{--bg:#dfe1e4;--surface:#ebedf0;--card:#fff;--line:#b4b8bf;--txt:#232428;--muted:#5e6168;--shadow:0 2px 10px rgba(0,0,0,.07)}");
  html += F("*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.55 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;min-height:100vh}");
  html += F(".wrap{max-width:920px;margin:0 auto;padding:clamp(.55rem,2vw,1.2rem)}");
  html += F(".site-h{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:1rem 1.15rem;margin-bottom:1rem;box-shadow:var(--shadow)}");
  html += F(".site-t{margin:0;font-size:clamp(1.02rem,2.3vw,1.32rem);font-weight:650;letter-spacing:-.02em}");
  html += F(".site-n{display:flex;flex-wrap:wrap;gap:.4rem;margin-top:.8rem}");
  html += F(".site-na{padding:.4rem .8rem;border-radius:11px;border:1px solid var(--line);background:var(--surface);color:var(--txt);text-decoration:none;font-size:.87rem}");
  html += F(".site-na:hover{background:#e2e4e8}.site-na[aria-current=page]{background:var(--txt);color:var(--card);border-color:var(--txt)}");
  html += F(".site-m{margin-bottom:1rem}");
  html += F(".card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:1rem 1.15rem;margin-bottom:1rem;box-shadow:var(--shadow)}");
  html += F(".card > h2,.card h2.section{margin:0 0 .7rem;font-size:.76rem;font-weight:650;letter-spacing:.07em;color:var(--muted);text-transform:uppercase}");
  html += F(".breadcrumb{font-size:.88rem;color:var(--muted);margin:0 0 .7rem}.breadcrumb strong{color:var(--txt)}");
  html += F(".btnrow{display:flex;flex-wrap:wrap;gap:.32rem;align-items:center}");
  html += F("button,input[type=submit]{font:inherit;font-size:.86rem;padding:.36rem .72rem;border-radius:11px;border:1px solid var(--line);background:var(--surface);color:var(--txt);cursor:pointer}");
  html += F("button:hover,input[type=submit]:hover{background:#dde0e5}");
  html += F("input[type=text],input[type=password],input[type=file],input[type=number]{font:inherit;padding:.45rem .65rem;border:1px solid var(--line);border-radius:11px;background:#fff;width:100%;max-width:22rem}");
  html += F(".form-row{margin-bottom:.62rem}.form-row label{display:block;font-size:.82rem;color:var(--muted);margin-bottom:.28rem;font-weight:500}");
  html += F(".alert{border:1px solid var(--line);border-radius:12px;padding:.72rem 1rem;margin-bottom:1rem;font-size:.9rem}");
  html += F(".alert.ok{background:#e6e8ec}.alert.err{background:#ebecef;color:#333}");
  html += F(".grid-2{display:grid;grid-template-columns:repeat(auto-fit,minmax(236px,1fr));gap:.85rem}");
  html += F(".tile{display:block;border:1px solid var(--line);border-radius:16px;padding:1.05rem 1.15rem;background:var(--card);text-decoration:none;color:var(--txt);box-shadow:var(--shadow)}");
  html += F(".tile:hover{border-color:#9ea4ad}.tile-t{display:block;font-weight:650;margin-bottom:.32rem}.tile-d{display:block;font-size:.86rem;color:var(--muted);line-height:1.35}");
  html += F(".site-f{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:.72rem 1rem;font-size:.79rem;color:var(--muted);display:flex;flex-wrap:wrap;gap:.45rem 1.1rem}");
  html += F(".mono{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:.84rem}");
  html += F(".cfg-section{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:.65rem 1rem .85rem;margin-bottom:1rem;box-shadow:var(--shadow)}");
  html += F(".cfg-sub{margin:0 0 .5rem;font-size:.72rem;font-weight:650;letter-spacing:.12em;text-transform:uppercase;color:var(--muted)}");
  html += F(".cfg-tabs{display:flex;flex-wrap:wrap;gap:.4rem;margin:0}");
  html += F(".cfg-tabs .site-na{padding:.45rem .9rem;border-radius:12px;font-size:.88rem}");
  html += F(".led-nrow{margin-bottom:1rem;max-width:12rem}");
  html += F(".led-rows{border-top:1px solid var(--line)}");
  html += F(".led-row{display:grid;grid-template-columns:2.2rem 1fr;gap:.55rem;align-items:start;padding:.6rem 0;border-bottom:1px solid var(--line)}");
  html += F(".led-num{font-weight:650;font-size:.92rem;padding-top:.2rem}");
  html += F(".led-colwrap{display:flex;flex-wrap:wrap;gap:.45rem .65rem;align-items:center}");
  html += F(".led-colbtn{display:flex;align-items:center;gap:.45rem}");
  html += F(".led-swatch{width:2.4rem;height:2.4rem;border-radius:10px;border:1px solid var(--line);cursor:pointer;flex-shrink:0}");
  html += F(".led-fn{flex:1;min-width:12rem;max-width:100%;font:inherit;padding:.38rem .5rem;border-radius:11px;border:1px solid var(--line);background:#fff}");
  html += F(".led-brilab{display:inline-flex;align-items:center;gap:.35rem;font-size:.82rem;color:var(--muted);white-space:nowrap}");
  html += F(".led-bri{width:6.5rem}");
  html += F(".led-briv{min-width:2.5rem;font-size:.82rem}");
  html += F(".led-test{font:inherit;font-size:.82rem;padding:.32rem .6rem}");
  html += F(".farby-row{grid-template-columns:minmax(0,15rem) 1fr}");
  html += F(".farby-lbl{font-size:.9rem;font-weight:600;padding-top:.2rem;line-height:1.35}");
  html += F(".modal-back{position:fixed;inset:0;background:rgba(0,0,0,.45);display:none;align-items:center;justify-content:center;z-index:100;padding:1rem}");
  html += F(".modal-back.on{display:flex}");
  html += F(".modal-card{background:var(--card);border-radius:16px;padding:1rem 1.1rem;max-width:22rem;width:100%;box-shadow:var(--shadow);border:1px solid var(--line)}");
  html += F(".modal-card h3{margin:0 0 .5rem;font-size:1rem}");
  html += F(".pal-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:.35rem;margin:.55rem 0}");
  html += F(".pal-cell{aspect-ratio:1;border-radius:8px;border:2px solid var(--line);cursor:pointer;padding:0}");
  html += F(".pal-cell.on{outline:2px solid var(--txt);outline-offset:2px}");
  html += F(".modal-prev{width:100%;height:2.5rem;border-radius:10px;border:1px solid var(--line);margin:.35rem 0}");
  html += F(".shade-row{display:flex;align-items:center;gap:.5rem;margin:.35rem 0;font-size:.85rem;color:var(--muted)}");
  html += F(".shade-row input[type=range]{flex:1}");
  html += F(".modal-actions{display:flex;gap:.4rem;justify-content:flex-end;margin-top:.65rem}");
  html += F("@media(max-width:540px){input[type=text],input[type=password],input[type=file],input[type=number]{max-width:100%}.site-na{padding:.42rem .65rem}}");
  html += F("</style></head><body><div class=\"wrap\">");
}

static void rx_www_emit_nav(String& html, const char* nav) {
  html += F("<header class=\"site-h\"><p class=\"site-t\">");
  {
    String ap = rx_cfg.ap_ssid;
    ap.trim();
    if (ap.length() == 0) ap = F("AP");
    html += rx_www_htmlEscape(ap);
    html += F(" \u00b7 ");
    html += String((unsigned)rx_batt_read_mv_cached());
    html += F(" mV</p><nav class=\"site-n\" aria-label=\"Hlavná navigácia\">");
  }
  html += F("<a class=\"site-na\" href=\"/config/serva\"");
  if (nav && strcmp(nav, "cfg") == 0) html += F(" aria-current=\"page\"");
  html += F(">Nastavenia</a>");
  html += F("<a class=\"site-na\" href=\"/config/wifi\"");
  if (nav && strcmp(nav, "wifi") == 0) html += F(" aria-current=\"page\"");
  html += F(">Sieť</a>");
  html += F("<a class=\"site-na\" href=\"/config/failsafe\"");
  if (nav && strcmp(nav, "fs") == 0) html += F(" aria-current=\"page\"");
  html += F(">Fail-safe</a>");
  html += F("<a class=\"site-na\" href=\"/config/espnow\"");
  if (nav && strcmp(nav, "esp") == 0) html += F(" aria-current=\"page\"");
  html += F(">Live</a>");
  html += F("<a class=\"site-na\" href=\"/config/firmware\"");
  if (nav && strcmp(nav, "fw") == 0) html += F(" aria-current=\"page\"");
  html += F(">Firmware</a>");
  html += F("</nav></header>");
}

static void rx_www_emit_footer(String& html) {
  html += F("<footer class=\"site-f\"><span>AP ");
  html += WiFi.softAPIP().toString();
  html += F("</span><span>STA ");
  if (WiFi.status() == WL_CONNECTED)
    html += WiFi.localIP().toString();
  else
    html += F("—");
  html += F("</span><span class=\"mono\">Zostavené ");
  html += FIRMWARE_BUILD_DATETIME;
  html += F("</span></footer></div></body></html>");
}

static void rx_www_page_start(String& html, const char* title, const char* nav) {
  rx_www_emit_head(html, title);
  rx_www_emit_nav(html, nav);
  html += F("<main class=\"site-m\">");
}

static void rx_www_page_end(String& html) {
  html += F("</main>");
  rx_www_emit_footer(html);
}

/** Záložky pod Nastaveniami (Serva / LED / Farby / Ostatné). */
static void rx_www_emit_cfg_tabs(String& html, const char* cur) {
  html += F("<div class=\"cfg-section\"><p class=\"cfg-sub\">Nastavenia</p><nav class=\"cfg-tabs\" aria-label=\"Záložky nastavení\">");
  html += F("<a class=\"site-na\" href=\"/config/serva\"");
  if (cur && strcmp(cur, "serva") == 0) html += F(" aria-current=\"page\"");
  html += F(">Serva</a>");
  html += F("<a class=\"site-na\" href=\"/config/led\"");
  if (cur && strcmp(cur, "led") == 0) html += F(" aria-current=\"page\"");
  html += F(">LED</a>");
  html += F("<a class=\"site-na\" href=\"/config/farby\"");
  if (cur && strcmp(cur, "farby") == 0) html += F(" aria-current=\"page\"");
  html += F(">Farby</a>");
  html += F("<a class=\"site-na\" href=\"/config/ostatne\"");
  if (cur && strcmp(cur, "ostatne") == 0) html += F(" aria-current=\"page\"");
  html += F(">Ostatné</a>");
  html += F("</nav></div>");
}

void rx_www_handleRootRedirect(AsyncWebServerRequest* request) {
  rx_www_sendRedirect(request, "/config");
}

void rx_www_handleConfigHub(AsyncWebServerRequest* request) {
  rx_www_sendRedirect(request, "/config/serva");
}

void rx_www_handleConfigServa(AsyncWebServerRequest* request) {
  String html;
  rx_www_page_start(html, "Nastavenia — Serva", "cfg");
  rx_www_emit_cfg_tabs(html, "serva");
  html += F("<div class=\"card\"><h2>Serva</h2>");
  html += F("<p class=\"breadcrumb\" style=\"margin-bottom:0\">Sem sa doplní nastavenie serv.</p></div>");
  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

void rx_www_handleConfigLed(AsyncWebServerRequest* request) {
  RxLedCfg lc;
  rx_led_prefs_load(lc);

  String html;
  rx_www_page_start(html, "Nastavenia — LED", "cfg");
  rx_www_emit_cfg_tabs(html, "led");
  if (request->hasParam("err")) html += F("<div class=\"card alert err\">Uloženie zlyhalo (skontroluj vstupy alebo flash).</div>");

  html += F("<div class=\"card\"><p class=\"breadcrumb\">Počet diód na páse a funkcia pre každú pozíciu. Farbu a jas nastav v záložke <a class=\"site-na\" href=\"/config/farby\">Farby</a> (platí pre celú skupinu s rovnakou funkciou).</p>");
  html += F("<form method=\"post\" action=\"/config/led/save\" id=\"ledForm\" autocomplete=\"off\">");
  html += F("<div class=\"form-row led-nrow\"><label for=\"led_n\">Počet LED</label>");
  html += F("<input type=\"number\" id=\"led_n\" name=\"n\" min=\"0\" max=\"");
  html += String(RX_LED_MAX);
  html += F("\" value=\"0\"></div>");
  html += F("<div id=\"ledRows\" class=\"led-rows\"></div>");
  html += F("</form></div>");

  html += F("<script>(function(){var MAX=");
  html += String(RX_LED_MAX);
  html += F(";");
  html += F("var FN=");
  html += '[';
  for (uint8_t i = 0; i < RX_LED_FN_NUM; i++) {
    if (i) html += ',';
    html += F("{\"id\":");
    html += String(i);
    html += F(",\"l\":\"");
    html += rx_www_jsonStringAttr(String(rx_led_fn_label(i)));
    html += F("\"}");
  }
  html += F("];var INIT_N=");
  html += String(lc.count);
  html += F(",INIT_ROWS=[");
  for (int i = 0; i < lc.count; i++) {
    if (i) html += ',';
    html += F("{\"f\":");
    html += String(lc.fn[i]);
    html += F("}");
  }
  html += F("];");
  html += F("function fnOptions(sel){var s='';FN.forEach(function(o){s+='<option value=\"'+o.id+'\"'+(parseInt(o.id,10)===sel?' selected':'')+'>'+o.l+'</option>';});return s;}");
  html += F("function addRow(i,f){var d=document.createElement('div');d.className='led-row';d.innerHTML='<span class=\"led-num\">'+(i+1)+'</span><div class=\"led-colwrap\"><select class=\"led-fn\" name=\"f'+i+'\">'+fnOptions(f)+'</select><button type=\"button\" class=\"led-test\">Test</button></div>';document.getElementById('ledRows').appendChild(d);d.querySelector('.led-fn').onchange=scheduleSave;d.querySelector('.led-test').onclick=function(){saveNow().then(function(j){if(j&&j.ok)return fetch('/config/led/test',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'i='+i,credentials:'same-origin'});});};}");
  html += F("function syncRows(){var n=parseInt(document.getElementById('led_n').value,10)||0;if(n<0)n=0;if(n>MAX)n=MAX;document.getElementById('led_n').value=n;var box=document.getElementById('ledRows');var old=[];for(var i=0;i<box.children.length;i++){var fi=box.children[i].querySelector('select');old.push({f:parseInt(fi.value,10)||0});}box.innerHTML='';for(var j=0;j<n;j++){var o=old[j]||{f:0};addRow(j,o.f);}scheduleSave();}");
  html += F("var saveT=null;function saveNow(){var fd=new FormData(document.getElementById('ledForm'));var p=new URLSearchParams();fd.forEach(function(v,k){p.append(k,v);});return fetch('/config/led/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','X-Led-Save':'1'},body:p.toString(),credentials:'same-origin'}).then(function(r){return r.json().catch(function(){return{ok:0};});});}function scheduleSave(){clearTimeout(saveT);saveT=setTimeout(function(){saveNow();},400);}");
  html += F("document.getElementById('ledForm').addEventListener('submit',function(e){e.preventDefault();saveNow();});");
  html += F("var ledN=document.getElementById('led_n'),rowDeb=null;function debounceSync(){clearTimeout(rowDeb);rowDeb=setTimeout(syncRows,220);}ledN.addEventListener('input',debounceSync);ledN.addEventListener('change',syncRows);");
  html += F("ledN.value=INIT_N;for(var j=0;j<INIT_N;j++){var r=INIT_ROWS[j]||{f:0};addRow(j,parseInt(r.f,10)||0);}");
  html += F("})();</script>");

  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

static void rx_www_led_save_err(AsyncWebServerRequest* request, bool ajax) {
  if (ajax)
    request->send(400, "application/json; charset=utf-8", "{\"ok\":0}");
  else
    rx_www_sendRedirect(request, "/config/led?err=1");
}

void rx_www_handleConfigLedSave(AsyncWebServerRequest* request) {
  const bool ajax = request->hasHeader("X-Led-Save");
  if (!request->hasArg("n")) {
    rx_www_led_save_err(request, ajax);
    return;
  }
  int n = request->arg("n").toInt();
  if (n < 0 || n > RX_LED_MAX) {
    rx_www_led_save_err(request, ajax);
    return;
  }
  RxLedCfg c;
  rx_led_prefs_load(c);
  c.count = (uint8_t)n;
  for (int i = 0; i < n; i++) {
    String kf = "f" + String(i);
    if (!request->hasArg(kf.c_str())) {
      rx_www_led_save_err(request, ajax);
      return;
    }
    int fn = request->arg(kf.c_str()).toInt();
    if (fn < 0 || fn >= RX_LED_FN_NUM) fn = RX_LED_FN_PARKING;
    c.fn[i] = (uint8_t)fn;
  }
  if (!rx_led_prefs_save(c)) {
    if (ajax)
      request->send(500, "application/json; charset=utf-8", "{\"ok\":0}");
    else
      rx_www_sendRedirect(request, "/config/led?err=1");
    return;
  }
  rx_strip_request_reinit();
  if (ajax)
    request->send(200, "application/json; charset=utf-8", "{\"ok\":1}");
  else
    rx_www_sendRedirect(request, "/config/led");
}

void rx_www_handleConfigLedTest(AsyncWebServerRequest* request) {
  if (!request->hasArg("i")) {
    request->send(400, "application/json; charset=utf-8", "{\"ok\":0,\"err\":\"i\"}");
    return;
  }
  unsigned idx = (unsigned)request->arg("i").toInt();
  RxLedCfg c;
  rx_led_prefs_load(c);
  if (idx >= c.count) {
    request->send(400, "application/json; charset=utf-8", "{\"ok\":0,\"err\":\"range\"}");
    return;
  }
  rx_strip_request_test_led(idx);
  request->send(200, "application/json; charset=utf-8", "{\"ok\":1}");
}

static void rx_www_farby_save_err(AsyncWebServerRequest* request, bool ajax) {
  if (ajax)
    request->send(400, "application/json; charset=utf-8", "{\"ok\":0}");
  else
    rx_www_sendRedirect(request, "/config/farby?err=1");
}

void rx_www_handleConfigFarby(AsyncWebServerRequest* request) {
  RxLedCfg lc;
  rx_led_prefs_load(lc);
  String html;
  rx_www_page_start(html, "Nastavenia — Farby", "cfg");
  rx_www_emit_cfg_tabs(html, "farby");
  if (request->hasParam("err")) html += F("<div class=\"card alert err\">Uloženie zlyhalo (skontroluj vstupy alebo flash).</div>");

  html += F("<div class=\"card\"><p class=\"breadcrumb\">Iba <strong>základné skupiny</strong>: zložené funkcie (park.+stret., …) používajú farbu príslušného základu (napr. parkovanie). Smerovky ľavá aj pravá zdieľajú jeden riadok. Mapovanie diód: <a class=\"site-na\" href=\"/config/led\">LED</a>.</p>");
  html += F("<form method=\"post\" action=\"/config/farby/save\" id=\"farbyForm\" autocomplete=\"off\">");
  for (uint8_t i = 0; i < RX_LED_STYLE_NUM; i++) {
    char hb[7];
    snprintf(hb, sizeof(hb), "%02X%02X%02X", lc.style_rgb[i][0], lc.style_rgb[i][1], lc.style_rgb[i][2]);
    html += F("<div class=\"led-row farby-row\"><span class=\"farby-lbl\">");
    html += rx_www_htmlEscape(String(rx_led_style_label(i)));
    html += F("</span><div class=\"led-colwrap\"><div class=\"led-colbtn\"><button type=\"button\" class=\"led-swatch\" id=\"swf");
    html += String((unsigned)i);
    html += F("\" style=\"background:#");
    html += hb;
    html += F("\"></button><span class=\"mono\">#");
    html += hb;
    html += F("</span></div><label class=\"led-brilab\">Jas <input type=\"range\" class=\"led-bri\" name=\"fb");
    html += String((unsigned)i);
    html += F("\" min=\"0\" max=\"100\" value=\"");
    html += String((int)lc.style_bri[i]);
    html += F("\"/></label><span class=\"led-briv\">");
    html += String((int)lc.style_bri[i]);
    html += F("%</span><button type=\"button\" class=\"led-test\" data-fi=\"");
    html += String((unsigned)i);
    html += F("\">Test</button><input type=\"hidden\" name=\"fh");
    html += String((unsigned)i);
    html += F("\" value=\"");
    html += hb;
    html += F("\"/></div></div>");
  }
  html += F("</form></div>");

  html += F("<div class=\"modal-back\" id=\"colModal\" role=\"dialog\" aria-modal=\"true\"><div class=\"modal-card\"><h3>Farba skupiny</h3>");
  html += F("<p class=\"breadcrumb\" style=\"margin:0 0 .35rem\">Vyber základnú farbu, potom odtieň smerom k bielej (0&nbsp;%) až plná paleta (100&nbsp;%).</p>");
  html += F("<div class=\"pal-grid\" id=\"palGrid\"></div>");
  html += F("<div class=\"shade-row\"><span>Odtieň</span><input type=\"range\" id=\"shadeSl\" min=\"0\" max=\"100\" value=\"100\"></div>");
  html += F("<div class=\"modal-prev\" id=\"modalPrev\"></div>");
  html += F("<div class=\"modal-actions\"><button type=\"button\" id=\"modalCancel\">Zrušiť</button><button type=\"button\" id=\"modalOk\">OK</button></div></div></div>");

  html += F("<script>(function(){var PAL=['#FFFFFF','#F5E6D3','#FFEA00','#FF8000','#00C030','#FF0000','#0066FF','#FF6BB5'];");
  html += F("var mx=-1,sPal=0;function hex(t){t=String(t||'').replace(/[^0-9A-Fa-f]/g,'');if(t.length<6)t=(t+'000000').slice(0,6);return t.toUpperCase().slice(0,6);}");
  html += F("function rgbFromHex(h){h=hex(h);return{r:parseInt(h.slice(0,2),16)||0,g:parseInt(h.slice(2,4),16)||0,b:parseInt(h.slice(4,6),16)||0};}");
  html += F("function hexFromRgb(r,g,b){function c(x){x=Math.max(0,Math.min(255,x|0));return (x<16?'0':'')+x.toString(16).toUpperCase();}return c(r)+c(g)+c(b);}");
  html += F("function mixWhite(rr,gg,bb,k){k=Math.max(0,Math.min(100,k))/100;return [Math.round(rr*k+255*(1-k)),Math.round(gg*k+255*(1-k)),Math.round(bb*k+255*(1-k))];}");
  html += F("function shadeFromStored(r,p){var ks=[];if(p.r<255)ks.push((255-r.r)/(255-p.r));if(p.g<255)ks.push((255-r.g)/(255-p.g));if(p.b<255)ks.push((255-r.b)/(255-p.b));if(!ks.length)return 100;var s=0;for(var i=0;i<ks.length;i++)s+=ks[i];var k=s/ks.length;if(!isFinite(k)||k<0)k=0;if(k>1)k=1;return Math.round(100*k);}");
  html += F("function buildPal(){var g=document.getElementById('palGrid');g.innerHTML='';PAL.forEach(function(col,idx){var b=document.createElement('button');b.type='button';b.className='pal-cell'+(idx===sPal?' on':'');b.style.background=col;b.onclick=function(){sPal=idx;buildPal();drawPrev();};g.appendChild(b);});}");
  html += F("function drawPrev(){var sol=parseInt(document.getElementById('shadeSl').value,10);if(isNaN(sol))sol=100;sol=Math.max(0,Math.min(100,sol));var p=rgbFromHex(PAL[sPal].slice(1));var m=mixWhite(p.r,p.g,p.b,sol);document.getElementById('modalPrev').style.background='#'+hexFromRgb(m[0],m[1],m[2]);}");
  html += F("function openModal(fid){mx=fid;var h=document.querySelector('input[name=\"fh'+fid+'\"]');var cur=(h&&h.value)?h.value:'808080';var r=rgbFromHex(cur),best=0,bd=1e9;PAL.forEach(function(cc,idx){var p=rgbFromHex(cc.slice(1));var d=(r.r-p.r)*(r.r-p.r)+(r.g-p.g)*(r.g-p.g)+(r.b-p.b)*(r.b-p.b);if(d<bd){bd=d;best=idx;}});sPal=best;var pb=rgbFromHex(PAL[sPal].slice(1));document.getElementById('shadeSl').value=shadeFromStored(r,pb);buildPal();drawPrev();document.getElementById('colModal').classList.add('on');}");
  html += F("function closeModal(ok){if(ok&&mx>=0){var p=rgbFromHex(PAL[sPal].slice(1));var m=mixWhite(p.r,p.g,p.b,parseInt(document.getElementById('shadeSl').value,10));var H=hexFromRgb(m[0],m[1],m[2]);var hi=document.querySelector('input[name=\"fh'+mx+'\"]');if(hi)hi.value=H;var sw=document.getElementById('swf'+mx);if(sw)sw.style.background='#'+H;var lb=sw&&sw.nextElementSibling;if(lb)lb.textContent='#'+H;scheduleSave();}document.getElementById('colModal').classList.remove('on');mx=-1;}");
  html += F("document.getElementById('shadeSl').addEventListener('input',drawPrev);document.getElementById('modalOk').onclick=function(){closeModal(true);};document.getElementById('modalCancel').onclick=function(){closeModal(false);};document.getElementById('colModal').onclick=function(e){if(e.target===this)closeModal(false);};");
  html += F("var ST_NUM=");
  html += String((unsigned)RX_LED_STYLE_NUM);
  html += F(";for(var fi=0;fi<ST_NUM;fi++){(function(fid){var el=document.getElementById('swf'+fid);if(el)el.onclick=function(){openModal(fid);};})(fi);}");
  html += F("document.querySelectorAll('#farbyForm .farby-row').forEach(function(row){var br=row.querySelector('.led-bri'),bv=row.querySelector('.led-briv');if(br&&bv)br.oninput=function(){bv.textContent=br.value+'%';scheduleSave();};});");
  html += F("var saveT=null;function saveNow(){var fd=new FormData(document.getElementById('farbyForm'));var p=new URLSearchParams();fd.forEach(function(v,k){p.append(k,v);});return fetch('/config/farby/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','X-Farby-Save':'1'},body:p.toString(),credentials:'same-origin'}).then(function(r){return r.json().catch(function(){return{ok:0};});});}function scheduleSave(){clearTimeout(saveT);saveT=setTimeout(function(){saveNow();},400);}");
  html += F("document.getElementById('farbyForm').addEventListener('submit',function(e){e.preventDefault();saveNow();});");
  html += F("document.querySelectorAll('button.led-test[data-fi]').forEach(function(btn){btn.onclick=function(){var fi=btn.getAttribute('data-fi');saveNow().then(function(j){if(j&&j.ok)return fetch('/config/farby/test',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'fi='+fi,credentials:'same-origin'});});};});");
  html += F("})();</script>");

  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

void rx_www_handleConfigFarbySave(AsyncWebServerRequest* request) {
  const bool ajax = request->hasHeader("X-Farby-Save");
  RxLedCfg c;
  rx_led_prefs_load(c);
  for (uint8_t i = 0; i < RX_LED_STYLE_NUM; i++) {
    String kh = "fh" + String(i);
    String kb = "fb" + String(i);
    if (!request->hasArg(kh.c_str())) {
      rx_www_farby_save_err(request, ajax);
      return;
    }
    String hx = request->arg(kh.c_str());
    hx.trim();
    if (hx.startsWith("#")) hx = hx.substring(1);
    hx.toUpperCase();
    uint8_t rgb[3];
    if (!rx_led_parse_hex6(hx, rgb)) {
      rx_www_farby_save_err(request, ajax);
      return;
    }
    int br = request->hasArg(kb.c_str()) ? request->arg(kb.c_str()).toInt() : 100;
    if (br < 0) br = 0;
    if (br > 100) br = 100;
    c.style_rgb[i][0] = rgb[0];
    c.style_rgb[i][1] = rgb[1];
    c.style_rgb[i][2] = rgb[2];
    c.style_bri[i] = (uint8_t)br;
  }
  if (!rx_led_prefs_save(c)) {
    if (ajax)
      request->send(500, "application/json; charset=utf-8", "{\"ok\":0}");
    else
      rx_www_sendRedirect(request, "/config/farby?err=1");
    return;
  }
  rx_strip_request_reinit();
  if (ajax)
    request->send(200, "application/json; charset=utf-8", "{\"ok\":1}");
  else
    rx_www_sendRedirect(request, "/config/farby");
}

void rx_www_handleConfigFarbyTest(AsyncWebServerRequest* request) {
  if (!request->hasArg("fi")) {
    request->send(400, "application/json; charset=utf-8", "{\"ok\":0,\"err\":\"fi\"}");
    return;
  }
  int fi = request->arg("fi").toInt();
  if (fi < 0 || fi >= RX_LED_STYLE_NUM) {
    request->send(400, "application/json; charset=utf-8", "{\"ok\":0,\"err\":\"range\"}");
    return;
  }
  rx_strip_request_test_fn((uint8_t)fi);
  request->send(200, "application/json; charset=utf-8", "{\"ok\":1}");
}

void rx_www_handleLegacySvetlaRedirect(AsyncWebServerRequest* request) {
  rx_www_sendRedirect(request, "/config/led");
}

void rx_www_handleConfigOstatne(AsyncWebServerRequest* request) {
  String html;
  rx_www_page_start(html, "Nastavenia — Ostatné", "cfg");
  rx_www_emit_cfg_tabs(html, "ostatne");
  html += F("<div class=\"card\"><h2>Ostatné</h2>");
  html += F("<p class=\"breadcrumb\" style=\"margin-bottom:0\">Sem sa doplnia ostatné voľby.</p></div>");
  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

void rx_www_handleConfigFirmware(AsyncWebServerRequest* request) {
  String html;
  rx_www_page_start(html, "Firmware", "fw");
  html += F("<div class=\"card\"><h2>Aktualizácia z GitHub</h2>");
  html += F("<p class=\"breadcrumb\">Vyžaduje <strong>STA</strong> pripojenie na internet (domácu WiFi v sekcii Sieť). Uprav URL v súbore <span class=\"mono\">receiver_ota_urls.h</span> podľa svojich GitHub release tagov a názvu .bin.</p>");
  if (WiFi.status() != WL_CONNECTED) {
    html += F("<div class=\"card alert err\">STA nie je pripojené — GitHub OTA nie je dostupné. Najprv nastav domácu WiFi.</div>");
  }
  html += F("<div class=\"btnrow\" style=\"gap:.5rem;margin-top:.5rem\">");
  html += F("<form method=\"POST\" action=\"/config/firmware/github\" style=\"display:inline\">");
  html += F("<input type=\"hidden\" name=\"ch\" value=\"stable\"/><button type=\"submit\">Stiahnuť <strong>stabilnú</strong></button></form>");
  html += F("<form method=\"POST\" action=\"/config/firmware/github\" style=\"display:inline\">");
  html += F("<input type=\"hidden\" name=\"ch\" value=\"test\"/><button type=\"submit\">Stiahnuť <strong>testovaciu</strong></button></form>");
  html += F("</div>");
  html += F("<p class=\"breadcrumb\" style=\"margin-top:.7rem;margin-bottom:0\">Po stlačení stránku obnov; aktualizácia beží na zariadení a potom nasleduje reštart.</p></div>");

  html += F("<div class=\"card\"><h2>Nahratie súboru (.bin)</h2>");
  html += F("<p class=\"breadcrumb\">Vyber súbor <span class=\"mono\">.bin</span> z <strong>Sketch → Export kompilovaného binárneho súboru</strong> (rovnaká doska a rozloženie partícií ako pri nahrávaní cez USB).</p>");
  html += F("<div class=\"card alert err\" style=\"margin-bottom:1rem\">Nesprávny súbor môže zariadenie znefunkčniť — typ ESP a veľkosť flash musia sedieť.</div>");
  html += F("<form method=\"POST\" action=\"/config/firmware/update\" enctype=\"multipart/form-data\">");
  html += F("<div class=\"form-row\"><label for=\"fw\">Súbor firmvéru (.bin)</label>");
  html += F("<input id=\"fw\" type=\"file\" name=\"firmware\" accept=\".bin,application/octet-stream\" required></div>");
  html += F("<button type=\"submit\">Nahrať a aktualizovať</button></form></div>");
  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

static void rx_www_handleFirmwareDone(AsyncWebServerRequest* request) {
  if (Update.hasError()) {
    String html;
    rx_www_page_start(html, "Firmware", "fw");
    html += F("<div class=\"card alert err\"><strong>Chyba:</strong> zápis alebo veľkosť firmvéru. Skús iný .bin.</div>");
    html += F("<p><a class=\"site-na\" href=\"/config/firmware\">Späť</a></p>");
    rx_www_page_end(html);
    request->send(500, "text/html; charset=utf-8", html);
    Update.printError(Serial);
    return;
  }
  String html;
  rx_www_page_start(html, "Firmware", "fw");
  html += F("<div class=\"card alert ok\"><p>Firmware bol nahratý. Zariadenie sa reštartuje…</p></div>");
  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
  delay(1000);
  ESP.restart();
}

static void rx_www_handleFirmwareChunk(AsyncWebServerRequest* request, const String& filename, size_t index, uint8_t* data, size_t len, bool final) {
  (void)request;
  (void)filename;
  if (index == 0) {
    if (Update.isRunning()) Update.abort();
    Serial.println(F("RX OTA: zapis flash..."));
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
      return;
    }
  }
  if (Update.hasError()) return;
  if (len) {
    size_t w = Update.write(data, len);
    if (w != len) {
      Serial.printf("RX OTA write: ocakavane %u, zapisane %u\n", (unsigned)len, (unsigned)w);
    }
  }
  yield();
  if (final) {
    if (!Update.end(true)) {
      Update.printError(Serial);
    }
  }
}

void rx_www_handleFirmwareGithubPost(AsyncWebServerRequest* request) {
  if (WiFi.status() != WL_CONNECTED) {
    request->send(503, "text/html; charset=utf-8",
                  "<!DOCTYPE html><html><body><p>STA nie je pripojene. Najprv WiFi klient.</p></body></html>");
    return;
  }
  if (!request->hasParam("ch", true) && !request->hasParam("ch", false)) {
    request->send(400, "text/plain", "ch");
    return;
  }
  const AsyncWebParameter* p = request->getParam("ch", true);
  if (!p) p = request->getParam("ch", false);
  if (!p) {
    request->send(400, "text/plain", "ch");
    return;
  }
  String v = p->value();
  if (v == "stable")
    rx_ota_github_pending = 0;
  else if (v == "test")
    rx_ota_github_pending = 1;
  else {
    request->send(400, "text/plain", "bad ch");
    return;
  }
  String html;
  rx_www_page_start(html, "Firmware", "fw");
  html += F("<div class=\"card alert ok\"><p>Aktualizácia z GitHub sa spustila. O chvíľu obnov túto stránku alebo počkaj na reštart zariadenia (cca 1 min).</p>");
  html += F("<p class=\"breadcrumb\" style=\"margin-bottom:0\">Ak sa zariadenie zacyklí, nahraj správny .bin cez USB — pozri sériový monitor.</p></div>");
  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

void rx_www_handleWifiGet(AsyncWebServerRequest* request) {
  String html;
  rx_www_page_start(html, "Sieť (WiFi)", "wifi");
  if (request->hasParam("err")) html += F("<div class=\"card alert err\">Uloženie zlyhalo (flash / Preferences).</div>");

  html += F("<div class=\"card\"><h2>Siete</h2><form method=\"POST\" action=\"/config/wifi/save\">");
  html += F("<div class=\"form-row\"><label for=\"ap_ssid\">AP SSID (receiver ESP)</label>");
  html += F("<input id=\"ap_ssid\" type=\"text\" name=\"ap_ssid\" maxlength=\"32\" required value=\"");
  html += rx_www_htmlEscape(rx_cfg.ap_ssid);
  html += F("\"></div>");
  html += F("<div class=\"form-row\"><label for=\"ap_pw\">AP heslo (min. 8 znakov pre WPA2)</label>");
  html += F("<input id=\"ap_pw\" type=\"password\" name=\"ap_password\" maxlength=\"64\" value=\"");
  html += rx_www_htmlEscape(rx_cfg.ap_password);
  html += F("\"></div>");
  html += F("<div class=\"form-row\"><label for=\"sta_ssid\">STA SSID (domáca WiFi, voliteľné)</label>");
  html += F("<input id=\"sta_ssid\" type=\"text\" name=\"sta_ssid\" maxlength=\"32\" value=\"");
  html += rx_www_htmlEscape(rx_cfg.sta_ssid);
  html += F("\"></div>");
  html += F("<div class=\"form-row\"><label for=\"sta_pw\">STA heslo</label>");
  html += F("<input id=\"sta_pw\" type=\"password\" name=\"sta_password\" maxlength=\"64\" value=\"");
  html += rx_www_htmlEscape(rx_cfg.sta_password);
  html += F("\"></div>");
  html += F("<button type=\"submit\">Uložiť a reštartovať</button></form>");
  html += F("<p class=\"breadcrumb\" style=\"margin-top:1rem;margin-bottom:0\">Prázdne STA SSID = klient STA sa nespustí. Predvolene: <span class=\"mono\">receiver</span> / <span class=\"mono\">12345678</span>.</p>");
  html += F("</div>");

  html += F("<div class=\"card\"><h2>Spárovanie ESP-NOW</h2>");
  {
    String bound = rx_prefs_get_bound_tx_mac();
    if (bound.length() > 0) {
      html += F("<p class=\"breadcrumb\">Uložený MAC vysielača: <span class=\"mono\">");
      html += rx_www_htmlEscape(bound);
      html += F("</span></p><form method=\"POST\" action=\"/config/wifi/clear_tx\"><button type=\"submit\">Odstrániť spárovanie</button></form>");
    } else {
      html += F("<p class=\"breadcrumb\" style=\"margin-bottom:0\">Žiadne. Po uložení modelu na vysielači sa sem uloží jeho MAC (správa PAIR_BIND).</p>");
    }
  }
  html += F("</div>");

  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

void rx_www_handleWifiSave(AsyncWebServerRequest* request) {
  if (!request->hasArg("ap_ssid")) {
    rx_www_sendRedirect(request, "/config/wifi?err=1");
    return;
  }
  RxWifiCfg n;
  n.ap_ssid = request->arg("ap_ssid");
  n.ap_password = request->hasArg("ap_password") ? request->arg("ap_password") : String();
  n.sta_ssid = request->hasArg("sta_ssid") ? request->arg("sta_ssid") : String();
  n.sta_password = request->hasArg("sta_password") ? request->arg("sta_password") : String();
  n.ap_ssid.trim();
  n.sta_ssid.trim();
  if (n.ap_ssid.length() == 0) {
    rx_www_sendRedirect(request, "/config/wifi?err=1");
    return;
  }
  if (!rx_prefs_save(n)) {
    rx_www_sendRedirect(request, "/config/wifi?err=1");
    return;
  }
  rx_cfg = n;
  String html;
  rx_www_page_start(html, "Uložené", "wifi");
  html += F("<div class=\"card alert ok\"><p>Nastavenie uložené do Preferences. Reštart zariadenia…</p>");
  html += F("<p class=\"breadcrumb\" style=\"margin-bottom:0\">Potom sa znova pripoj na AP (alebo použi STA IP ak je STA zapnuté).</p></div>");
  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
  delay(600);
  ESP.restart();
}

void rx_www_handleWifiClearTx(AsyncWebServerRequest* request) {
  if (!rx_prefs_clear_bound_tx_mac()) {
    rx_www_sendRedirect(request, "/config/wifi?err=1");
    return;
  }
  rx_www_sendRedirect(request, "/config/wifi");
}

void rx_www_handleFailsafeGet(AsyncWebServerRequest* request) {
  uint16_t v = rx_prefs_get_failsafe_steer_us();
  String html;
  rx_www_page_start(html, "Fail-safe", "fs");
  if (request->hasParam("err")) html += F("<div class=\"card alert err\">Neplatn\u00e1 hodnota (rozsah 1000\u20132000).</div>");
  html += F("<div class=\"card\"><h2>Riadenie pri strate sign\u00e1lu</h2>");
  html += F("<p class=\"breadcrumb\">Hodnota v \u00b5s (1000\u20132000). <strong>Uklad\u00e1 sa hne\u010f</strong> po zmene (servo v re\u017eime fail-safe sa prejav\u00ed pri najb\u013e\u017e\u0161ej strate spojenia). Plyn pri strate v\u017edy 1500 \u00b5s. Pred prv\u00fdm platn\u00fdm paketom ESC ");
  html += String(RX_BOOT_ESC_US);
  html += F(" \u00b5s.</p>");
  html += F("<p id=\"fsstat\" class=\"breadcrumb\" style=\"min-height:1.2em\"></p>");
  html += F("<form id=\"fsForm\" method=\"POST\" action=\"/config/failsafe/save\" onsubmit=\"return false;\"><div class=\"form-row\"><label for=\"fs\">Servo STEERING (\u00b5s)</label>");
  html += F("<input id=\"fs\" type=\"number\" name=\"fs_steer\" min=\"1000\" max=\"2000\" required value=\"");
  html += String((unsigned)v);
  html += F("\"></div><button type=\"button\" id=\"fsbtn\">Ulo\u017ei\u0165</button></form></div>");
  html += F("<script>(function(){var ipt=document.getElementById('fs'),btn=document.getElementById('fsbtn'),st=document.getElementById('fsstat'),t=null;");
  html += F("function save(){var v=parseInt(ipt.value,10);if(isNaN(v)||v<1000||v>2000){st.textContent='Rozsah 1000\u20132000.';return;}");
  html += F("st.textContent='Uklad\u00e1m\u2026';var b=new URLSearchParams();b.set('fs_steer',String(v));");
  html += F("fetch('/config/failsafe/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','X-Failsafe-Save':'1'},body:b.toString(),credentials:'same-origin'})");
  html += F(".then(function(r){return r.json();}).catch(function(){return{ok:0};}).then(function(j){");
  html += F("if(j&&j.ok){st.textContent='Ulo\u017een\u00e9.';setTimeout(function(){if(st.textContent.indexOf('Ulo')===0)st.textContent='';},2000);}");
  html += F("else st.textContent=(j&&j.err)?('Chyba: '+j.err):'Z\u00e1pis zlyhal.';}).catch(function(){st.textContent='Sie\u0165.';});}");
  html += F("function sched(){clearTimeout(t);t=setTimeout(save,300);}if(btn)btn.addEventListener('click',save);ipt.addEventListener('input',sched);ipt.addEventListener('change',save);})();</script>");
  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

void rx_www_handleFailsafeSave(AsyncWebServerRequest* request) {
  const bool ajax = request->hasHeader("X-Failsafe-Save");
  if (!request->hasParam("fs_steer", true)) {
    if (ajax)
      request->send(400, "application/json; charset=utf-8", "{\"ok\":0,\"err\":\"fields\"}");
    else
      rx_www_sendRedirect(request, "/config/failsafe?err=1");
    return;
  }
  int v = request->getParam("fs_steer", true)->value().toInt();
  if (v < 1000 || v > 2000) {
    if (ajax)
      request->send(400, "application/json; charset=utf-8", "{\"ok\":0,\"err\":\"range\"}");
    else
      rx_www_sendRedirect(request, "/config/failsafe?err=1");
    return;
  }
  if (!rx_prefs_set_failsafe_steer_us((uint16_t)v)) {
    if (ajax)
      request->send(500, "application/json; charset=utf-8", "{\"ok\":0,\"err\":\"nv\"}");
    else
      rx_www_sendRedirect(request, "/config/failsafe?err=1");
    return;
  }
  if (ajax)
    request->send(200, "application/json; charset=utf-8", "{\"ok\":1}");
  else
    rx_www_sendRedirect(request, "/config/failsafe?ok=1");
}

static void rx_www_handleEspnowLiveJson(AsyncWebServerRequest* request) {
  uint16_t st = 0, th = 0;
  bool link = false;
  rxesp_control_snapshot_us(&st, &th, &link, RXESP_LINK_TIMEOUT_MS);
  uint32_t now = millis();
  uint32_t last_ctrl = rxesp_control_last_ms();
  unsigned long age_ctrl = (last_ctrl == 0) ? 0UL : (unsigned long)(now - last_ctrl);

  char dmac[18];
  dmac[0] = 0;
  unsigned long disc_when = 0;
  uint32_t disc_hits = 0;
  rxesp_last_disc_info(dmac, &disc_when, &disc_hits);
  unsigned long age_disc = (disc_when == 0) ? 0UL : (unsigned long)(now - disc_when);

  String bound = rx_prefs_get_bound_tx_mac();

  String j;
  j.reserve(384);
  j = F("{\"ok\":1,\"link_ok\":");
  j += link ? F("true") : F("false");
  j += F(",\"steering_us\":");
  j += String((unsigned)st);
  j += F(",\"throttle_us\":");
  j += String((unsigned)th);
  j += F(",\"ever_control\":");
  j += rxesp_ever_received_control() ? F("true") : F("false");
  j += F(",\"last_control_ms\":");
  j += String((unsigned long)last_ctrl);
  j += F(",\"last_control_age_ms\":");
  j += String(age_ctrl);
  j += F(",\"timeout_ms\":");
  j += String((unsigned)RXESP_LINK_TIMEOUT_MS);
  j += F(",\"bound_tx\":\"");
  j += rx_www_jsonStringAttr(bound);
  j += F("\",\"discover_hits\":");
  j += String((unsigned long)disc_hits);
  j += F(",\"last_disc_mac\":\"");
  j += rx_www_jsonStringAttr(String(dmac));
  j += F("\",\"last_disc_ms\":");
  j += String((unsigned long)disc_when);
  j += F(",\"last_disc_age_ms\":");
  j += String(age_disc);
  j += F("}");
  request->send(200, "application/json; charset=utf-8", j);
}

void rx_www_handleEspnowLiveGet(AsyncWebServerRequest* request) {
  String html;
  rx_www_page_start(html, "Live — ESP-NOW", "esp");
  html += F("<div class=\"card\"><h2>CONTROL (posledn\u00e9 hodnoty)</h2>");
  html += F("<div class=\"tbl-wrap\"><table><tbody>");
  html += F("<tr><th>Spojenie (timeout ");
  html += String((unsigned)RXESP_LINK_TIMEOUT_MS);
  html += F(" ms)</th><td class=\"mono\" id=\"lv_link\">\u2014</td></tr>");
  html += F("<tr><th>STEERING (\u00b5s)</th><td class=\"mono\" id=\"lv_steer\">\u2014</td></tr>");
  html += F("<tr><th>THROTTLE (\u00b5s)</th><td class=\"mono\" id=\"lv_thr\">\u2014</td></tr>");
  html += F("<tr><th>Od posledn\u00e9ho CONTROL (ms)</th><td class=\"mono\" id=\"lv_age\">\u2014</td></tr>");
  html += F("<tr><th>U\u017e bol prijat\u00fd CONTROL</th><td class=\"mono\" id=\"lv_ever\">\u2014</td></tr>");
  html += F("</tbody></table></div></div>");

  html += F("<div class=\"card\"><h2>Pozadie</h2>");
  html += F("<div class=\"tbl-wrap\"><table><tbody>");
  html += F("<tr><th>Ulo\u017een\u00fd MAC vysiela\u010da (pair)</th><td class=\"mono\" id=\"lv_bound\">\u2014</td></tr>");
  html += F("<tr><th>DISCOVER \u2014 po\u010det</th><td class=\"mono\" id=\"lv_disc_n\">\u2014</td></tr>");
  html += F("<tr><th>DISCOVER \u2014 posledn\u00fd MAC</th><td class=\"mono\" id=\"lv_disc_mac\">\u2014</td></tr>");
  html += F("<tr><th>DISCOVER \u2014 pred (ms)</th><td class=\"mono\" id=\"lv_disc_age\">\u2014</td></tr>");
  html += F("</tbody></table></div>");
  html += F("<p class=\"breadcrumb\" style=\"margin-bottom:0\">API: <span class=\"mono\">GET /config/espnow/live</span> (JSON). Obnovenie str\u00e1nky: 250&nbsp;ms.</p></div>");

  html += F("<script>(function(){function u(i,t){var n=document.getElementById(i);if(n)n.textContent=t;}");
  html += F("function tick(){fetch('/config/espnow/live',{credentials:'same-origin'}).then(function(r){return r.json();}).then(function(j){");
  html += F("if(!j||!j.ok)return;");
  html += F("u('lv_link',j.link_ok?'\u00c1no (OK)':'Nie');u('lv_steer',String(j.steering_us));u('lv_thr',String(j.throttle_us));");
  html += F("u('lv_age',j.last_control_ms?String(j.last_control_age_ms):'\u2014');u('lv_ever',j.ever_control?'\u00c1no':'Nie');");
  html += F("u('lv_bound',j.bound_tx&&j.bound_tx.length?j.bound_tx:'\u2014');u('lv_disc_n',String(j.discover_hits));");
  html += F("u('lv_disc_mac',j.last_disc_mac&&j.last_disc_mac.length?j.last_disc_mac:'\u2014');");
  html += F("u('lv_disc_age',j.last_disc_ms?String(j.last_disc_age_ms):'\u2014');}).catch(function(){});}setInterval(tick,250);tick();})();</script>");

  rx_www_page_end(html);
  request->send(200, "text/html; charset=utf-8", html);
}

inline void rx_www_begin() {
  rx_server.on("/", HTTP_GET, rx_www_handleRootRedirect);
  rx_server.on("/config/wifi", HTTP_GET, rx_www_handleWifiGet);
  rx_server.on("/config/wifi/save", HTTP_POST, rx_www_handleWifiSave);
  rx_server.on("/config/wifi/clear_tx", HTTP_POST, rx_www_handleWifiClearTx);
  rx_server.on("/config/failsafe", HTTP_GET, rx_www_handleFailsafeGet);
  rx_server.on("/config/failsafe/save", HTTP_POST, rx_www_handleFailsafeSave);
  rx_server.on("/config/save", HTTP_POST, rx_www_handleWifiSave);
  rx_server.on("/config/serva", HTTP_GET, rx_www_handleConfigServa);
  rx_server.on("/config/led/save", HTTP_POST, rx_www_handleConfigLedSave);
  rx_server.on("/config/led/test", HTTP_POST, rx_www_handleConfigLedTest);
  rx_server.on("/config/led", HTTP_GET, rx_www_handleConfigLed);
  rx_server.on("/config/farby/save", HTTP_POST, rx_www_handleConfigFarbySave);
  rx_server.on("/config/farby/test", HTTP_POST, rx_www_handleConfigFarbyTest);
  rx_server.on("/config/farby", HTTP_GET, rx_www_handleConfigFarby);
  rx_server.on("/config/svetla", HTTP_GET, rx_www_handleLegacySvetlaRedirect);
  rx_server.on("/config/espnow/live", HTTP_GET, rx_www_handleEspnowLiveJson);
  rx_server.on("/config/espnow", HTTP_GET, rx_www_handleEspnowLiveGet);
  rx_server.on("/config/ostatne", HTTP_GET, rx_www_handleConfigOstatne);
  rx_server.on("/config/firmware", HTTP_GET, rx_www_handleConfigFirmware);
  rx_server.on("/config/firmware/update", HTTP_POST, rx_www_handleFirmwareDone, rx_www_handleFirmwareChunk);
  rx_server.on("/config/firmware/github", HTTP_POST, rx_www_handleFirmwareGithubPost);
  rx_server.on("/firmware", HTTP_GET, [](AsyncWebServerRequest* r) { rx_www_sendRedirect(r, "/config/firmware"); });
  rx_server.on("/firmware/update", HTTP_POST, rx_www_handleFirmwareDone, rx_www_handleFirmwareChunk);
  rx_server.on("/config", HTTP_GET, rx_www_handleConfigHub);
  rx_server.onNotFound([](AsyncWebServerRequest* r) { r->send(404, "text/plain", "Not found"); });
  rx_server.begin();
}

#endif
