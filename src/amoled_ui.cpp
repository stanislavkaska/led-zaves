#include "amoled_ui.h"
#include "hw_waveshare.h"
#include "smooth_font.h"
#include "config.h"
#include "debug.h"
#include "frame.h"
#include "station.h"
#include "settings.h"
#include "fairy_ble.h"
#include "wifi_setup.h"
#include "motifs.h"
#include "sky_data.h"
#include "time_sync.h"

#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

// ─── Barevná paleta (černý AMOLED + zelený nádech) ───────────────────────────
static constexpr uint16_t COL_BG          = 0x0000;  // čistá černá AMOLED
static constexpr uint16_t COL_PREVIEW_BG  = 0x0061;  // velmi tmavá zelenočerná pro matici
static constexpr uint16_t COL_CARD        = 0x0923;  // tmavě zelená karta (#0C2618)
static constexpr uint16_t COL_CARD_ACTIVE = 0x12C6;  // zvýrazněná smaragdová karta (#105931)
static constexpr uint16_t COL_CARD_BORDER = 0x1AC7;  // jemný zelený okraj (#185838)
static constexpr uint16_t COL_ACCENT      = 0x3731;  // svěží zelený akcent (#31E68C)
static constexpr uint16_t COL_TEXT        = 0xFFFF;  // bílá
static constexpr uint16_t COL_TEXT_DIM    = 0x8D93;  // zelenošedá (#8CB29C)
static constexpr uint16_t COL_OK          = 0x47E9;  // zářivá zelená (#42FF4A)
static constexpr uint16_t COL_OK_BG       = 0x0B24;  // sytý tmavě zelený podklad aktivního stavu
static constexpr uint16_t COL_WARN        = 0xFD20;  // oranžová (#FFA400)
static constexpr uint16_t COL_WARN_BG     = 0x3140;  // tmavě oranžový podklad štítku
static constexpr uint16_t COL_ERR         = 0xFB88;  // korálově červená (#FF7043)
static constexpr uint16_t COL_ERR_BG      = 0x3882;  // tmavě červený podklad štítku
static constexpr uint16_t COL_LED_OFF     = 0x1142;  // zhasnutá LED v náhledu
static constexpr uint16_t COL_DIVIDER     = 0x11C3;  // jemná oddělovací čára

// ─── Bezpečné okraje 480×480 displeje se zaoblenými rohy ─────────────────────
// Horní a spodní pás (y < 46 nebo y > 406) musí mít odsazení ~42 px od boků,
// aby žádný prvek ani text nezasahoval do zaobleného rohu skla.
static constexpr int TOP_PAD_X = 48;
static constexpr int BOT_X0    = 40;
static constexpr int BOT_W     = 400;   // x = 40..440
static constexpr int BOT_Y     = 403;
static constexpr int BOT_H     = 58;    // končí na y = 461 (19 px nad spodním okrajem)
static constexpr int MID_X0    = 26;
static constexpr int MID_W     = 428;   // x = 26..454

// ─── Obrazovky UI ────────────────────────────────────────────────────────────
enum class Page : uint8_t {
  Main = 0,
  Modes,
  Motifs,
  Draw,
  Info,
};

struct UiPrefs {
  uint8_t  amoledBright = 200;   // 60..255
  uint16_t sleepSec     = 60;    // 0 = nikdy nezhasínat
  bool     soundOn      = true;
};

Page     s_page           = Page::Main;
UiPrefs  s_prefs;
bool     s_prefsDirty     = false;
uint32_t s_prefsDirtyMs   = 0;
bool     s_dirty          = true;
bool     s_urgentDraw     = false;
bool     s_displayOn      = true;
bool     s_dimmed         = false;
bool     s_ignoreUntilUp  = false;
bool     s_dragBright     = false;
uint32_t s_lastInputMs    = 0;
uint32_t s_lastDrawMs     = 0;
uint32_t s_lastBgCheckMs  = 0;
int32_t  s_lastMinute     = -1;
uint8_t  s_lastBleState   = 0xFF;
uint8_t  s_lastWifiState  = 0xFF;
uint32_t s_lastUiState    = 0xFFFFFFFF;
uint32_t s_lastPwrState   = 0xFFFFFFFF;
bool     s_toastActive    = false;
Frame    s_lastFrame;
bool     s_hasLastFrame   = false;
uint8_t  s_motifPage      = 0;
uint16_t s_hueLut[181];
uint16_t s_hueDimLut[181];
bool     s_lutInited      = false;

// Kreslící plátno 20x20
Frame    s_drawFrame;
uint8_t  s_drawColor      = PX_RED;
bool     s_drawInited     = false;

// Zpráva na kontextovém řádku (dočasná zpětná vazba)
char     s_toast[48]      = "";
uint32_t s_toastUntilMs   = 0;

void clickSound(uint16_t freq = 1400, uint16_t ms = 18) {
  if (s_prefs.soundOn) hwBeep(freq, ms, 4200);
}

void setToast(const char* msg, uint32_t durMs = 1800) {
  strncpy(s_toast, msg, sizeof(s_toast) - 1);
  s_toast[sizeof(s_toast) - 1] = '\0';
  s_toastUntilMs = millis() + durMs;
  s_dirty = true;
}

void loadUiPrefs() {
  Preferences p;
  if (p.begin("amoled_ui", true)) {
    s_prefs.amoledBright = p.getUChar("bright", 200);
    s_prefs.sleepSec     = p.getUShort("sleep", 60);
    s_prefs.soundOn      = p.getBool("sound", true);
    p.end();
  }
  if (s_prefs.amoledBright < 50) s_prefs.amoledBright = 50;
}

void saveUiPrefsDeferred() {
  s_prefsDirty = true;
  s_prefsDirtyMs = millis();
}

void flushUiPrefsIfDue(uint32_t now) {
  if (!s_prefsDirty || (now - s_prefsDirtyMs < 1500)) return;
  s_prefsDirty = false;
  Preferences p;
  if (p.begin("amoled_ui", false)) {
    p.putUChar("bright", s_prefs.amoledBright);
    p.putUShort("sleep", s_prefs.sleepSec);
    p.putBool("sound", s_prefs.soundOn);
    p.end();
  }
}

uint16_t dim565(uint16_t c, uint8_t shift = 1) {
  uint8_t r = ((c >> 11) & 0x1F) >> shift;
  uint8_t g = ((c >> 5)  & 0x3F) >> shift;
  uint8_t b = (c & 0x1F) >> shift;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

// Převod Hello Fairy bajtu barvy (0..180 = hue/2, 255 = bílá, 254 = vypnuto) na RGB565
void initHueLut() {
  if (s_lutInited) return;
  for (int c = 0; c <= 180; c++) {
    const float h = (float)c * 2.0f;
    const float sector = h / 60.0f;
    const int   i = (int)sector % 6;
    const float f = sector - floorf(sector);
    float r = 0, g = 0, b = 0;
    switch (i) {
      case 0: r = 1.0f;     g = f;        b = 0.0f;     break;
      case 1: r = 1.0f - f; g = 1.0f;     b = 0.0f;     break;
      case 2: r = 0.0f;     g = 1.0f;     b = f;        break;
      case 3: r = 0.0f;     g = 1.0f - f; b = 1.0f;     break;
      case 4: r = f;        g = 0.0f;     b = 1.0f;     break;
      case 5: r = 1.0f;     g = 0.0f;     b = 1.0f - f; break;
    }
    const uint8_t R = (uint8_t)(r * 255.0f);
    const uint8_t G = (uint8_t)(g * 255.0f);
    const uint8_t B = (uint8_t)(b * 255.0f);
    const uint16_t rgb = ((uint16_t)(R & 0xF8) << 8) | ((uint16_t)(G & 0xFC) << 3) | (B >> 3);
    s_hueLut[c]    = rgb;
    s_hueDimLut[c] = dim565(rgb, 2);
  }
  s_lutInited = true;
}

uint16_t curtainByteToRgb565(uint8_t c) {
  if (c == PX_OFF) return COL_LED_OFF;
  if (c == PX_WHITE) return 0xFFFF;
  if (c > 180) return COL_LED_OFF;
  return s_hueLut[c];
}

// Rychlé vykreslení 20×20 LED matice přímo do PSRAM framebufferu (bez 800× fillCircle)
void drawLedMatrixFast(Arduino_Canvas* cv, int gx, int gy, int cell, const Frame& cur, bool hasFrame) {
  uint16_t* fb = cv->getFramebuffer();
  if (!fb) return;
  // 11x11 kruh: 0 = mimo, 1 = aura (r<=5), 2 = jádro (r<=4)
  static const uint8_t MASK[11][11] = {
    {0,0,0,1,1,1,1,1,0,0,0},
    {0,0,1,2,2,2,2,2,1,0,0},
    {0,1,2,2,2,2,2,2,2,1,0},
    {1,2,2,2,2,2,2,2,2,2,1},
    {1,2,2,2,2,2,2,2,2,2,1},
    {1,2,2,2,2,2,2,2,2,2,1},
    {1,2,2,2,2,2,2,2,2,2,1},
    {1,2,2,2,2,2,2,2,2,2,1},
    {0,1,2,2,2,2,2,2,2,1,0},
    {0,0,1,2,2,2,2,2,1,0,0},
    {0,0,0,1,1,1,1,1,0,0,0},
  };
  const uint16_t whiteDim = dim565(0xFFFF, 2);
  for (int y = 0; y < CURTAIN_H; y++) {
    const int cy = gy + 9 + y * cell + cell / 2;
    for (int x = 0; x < CURTAIN_W; x++) {
      const uint8_t c = hasFrame ? cur.get(x, y) : PX_OFF;
      const int cx = gx + 9 + x * cell + cell / 2;
      if (c == PX_OFF || (c > 180 && c != PX_WHITE)) {
        uint16_t* row = fb + (cy - 1) * LCD_WIDTH + (cx - 1);
        row[0] = COL_LED_OFF; row[1] = COL_LED_OFF; row[2] = COL_LED_OFF;
        row += LCD_WIDTH;
        row[0] = COL_LED_OFF; row[1] = COL_LED_OFF; row[2] = COL_LED_OFF;
        row += LCD_WIDTH;
        row[0] = COL_LED_OFF; row[1] = COL_LED_OFF; row[2] = COL_LED_OFF;
      } else {
        const uint16_t core = (c == PX_WHITE) ? 0xFFFF : s_hueLut[c];
        const uint16_t aura = (c == PX_WHITE) ? whiteDim : s_hueDimLut[c];
        const int y0 = cy - 5;
        const int x0 = cx - 5;
        for (int dy = 0; dy < 11; dy++) {
          uint16_t* row = fb + (y0 + dy) * LCD_WIDTH + x0;
          const uint8_t* m = MASK[dy];
          for (int dx = 0; dx < 11; dx++) {
            if (m[dx] == 2)      row[dx] = core;
            else if (m[dx] == 1) row[dx] = aura;
          }
        }
      }
    }
  }
}

const char* modeLabelCs(Station::Mode m) {
  switch (m) {
    case Station::Mode::Auto:     return "AUTOMAT";
    case Station::Mode::Clock:    return "HODINY";
    case Station::Mode::Plane:    return "LETADLA";
    case Station::Mode::Radar:    return "RADAR";
    case Station::Mode::Forecast: return "POČASÍ";
    case Station::Mode::Rotate:   return "STŘÍDÁNÍ";
    case Station::Mode::Motif:    return "MOTIVY";
  }
  return "AUTOMAT";
}

// Převod UTF-8 textu (včetně české diakritiky) na VELKÁ PÍSMENA
void toUpperCs(const char* src, char* dst, size_t cap) {
  if (!dst || cap == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  size_t out = 0;
  const char* p = src;
  while (*p && out + 1 < cap) {
    uint32_t cp = hwNextUtf8(p);
    if (!cp) break;
    if (cp >= 'a' && cp <= 'z') {
      cp -= 32;
    } else {
      switch (cp) {
        case 0x00E1: cp = 0x00C1; break; // á -> Á
        case 0x00E4: cp = 0x00C4; break; // ä -> Ä
        case 0x00E9: cp = 0x00C9; break; // é -> É
        case 0x00ED: cp = 0x00CD; break; // í -> Í
        case 0x00F3: cp = 0x00D3; break; // ó -> Ó
        case 0x00F4: cp = 0x00D4; break; // ô -> Ô
        case 0x00F6: cp = 0x00D6; break; // ö -> Ö
        case 0x00FA: cp = 0x00DA; break; // ú -> Ú
        case 0x00FC: cp = 0x00DC; break; // ü -> Ü
        case 0x00FD: cp = 0x00DD; break; // ý -> Ý
        case 0x010D: cp = 0x010C; break; // č -> Č
        case 0x010F: cp = 0x010E; break; // ď -> Ď
        case 0x011B: cp = 0x011A; break; // ě -> Ě
        case 0x013A: cp = 0x0139; break; // ĺ -> Ĺ
        case 0x013E: cp = 0x013D; break; // ľ -> Ľ
        case 0x0148: cp = 0x0147; break; // ň -> Ň
        case 0x0155: cp = 0x0154; break; // ŕ -> Ŕ
        case 0x0159: cp = 0x0158; break; // ř -> Ř
        case 0x0161: cp = 0x0160; break; // š -> Š
        case 0x0165: cp = 0x0164; break; // ť -> Ť
        case 0x016F: cp = 0x016E; break; // ů -> Ů
        case 0x017E: cp = 0x017D; break; // ž -> Ž
        default: break;
      }
    }
    if (cp < 0x80) {
      dst[out++] = (char)cp;
    } else if (cp < 0x800) {
      if (out + 2 >= cap) break;
      dst[out++] = (char)(0xC0 | (cp >> 6));
      dst[out++] = (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
      if (out + 3 >= cap) break;
      dst[out++] = (char)(0xE0 | (cp >> 12));
      dst[out++] = (char)(0x80 | ((cp >> 6) & 0x3F));
      dst[out++] = (char)(0x80 | (cp & 0x3F));
    }
  }
  dst[out] = '\0';
}

// Optické svislé vycentrování podle skutečné výšky velkých písmen ('A') v daném fontu.
// Řeší posun dolů způsobený horním prostorem pro háčky v font.lineHeight.
int fontCapMidOffset(const SmoothFont& font) {
  const SmoothGlyph* gA = smoothFindGlyph(font, 'A');
  return gA ? (int)gA->top + (int)gA->h / 2 : (int)font.lineHeight / 2;
}

void drawTextMid(Arduino_Canvas* cv, const SmoothFont& font, const char* text,
                 int cx, int cy, uint16_t fg) {
  smoothDrawTextCentered(cv, font, text, cx, cy - fontCapMidOffset(font), fg);
}

void drawTextLeftMid(Arduino_Canvas* cv, const SmoothFont& font, const char* text,
                     int x, int cy, uint16_t fg) {
  smoothDrawText(cv, font, text, x, cy - fontCapMidOffset(font), fg);
}

// Vybere největší vhodný font tak, aby se text vešel do maxW px bez přetečení
const SmoothFont& pickFitFont(const SmoothFont& pref, const char* text, int maxW) {
  if (smoothTextWidth(pref, text) <= maxW) return pref;
  if (&pref == &fontTitle24 && smoothTextWidth(fontButton22, text) <= maxW) return fontButton22;
  if ((&pref == &fontTitle24 || &pref == &fontButton22) && smoothTextWidth(fontMenu19, text) <= maxW) return fontMenu19;
  if (&pref != &fontTiny12 && smoothTextWidth(fontBadge16, text) <= maxW) return fontBadge16;
  if (&pref != &fontTiny12 && smoothTextWidth(fontSmall16, text) <= maxW) return fontSmall16;
  return fontTiny12;
}

bool hitRect(int tx, int ty, int x, int y, int w, int h) {
  return tx >= x && tx < (x + w) && ty >= y && ty < (y + h);
}

// ─── Vektorové mini-ikonky ───────────────────────────────────────────────────
void drawWifiIcon(Arduino_Canvas* cv, int cx, int cy, uint16_t col) {
  // Tři čisté oblouky Wi-Fi + spodní tečka
  cv->fillCircle(cx, cy + 5, 2, col);
  cv->drawArc(cx, cy + 5, 5, 6, 225, 315, col);
  cv->drawArc(cx, cy + 5, 9, 10, 225, 315, col);
  cv->drawArc(cx, cy + 5, 13, 14, 225, 315, col);
}

void drawBatteryIcon(Arduino_Canvas* cv, int x, int cy, int pct, bool charging,
                     bool connected, uint16_t col) {
  // Tělo baterie 24×14 px + čepička 3×6 px vpravo
  const int y = cy - 7;
  cv->drawRoundRect(x, y, 24, 14, 3, col);
  cv->fillRect(x + 24, cy - 3, 3, 6, col);

  if (connected) {
    int p = pct;
    if (p < 0) p = 0;
    if (p > 100) p = 100;
    int fillW = (p * 18 + 50) / 100;
    if (p > 0 && fillW < 2) fillW = 2;
    if (fillW > 18) fillW = 18;
    if (fillW > 0) {
      cv->fillRect(x + 3, y + 3, fillW, 8, col);
    }
  } else {
    // USB bez připojené baterie: jednoduchá středová čárka
    cv->fillRect(x + 5, cy - 1, 14, 2, col);
  }

  // Při nabíjení vykreslit kontrastní mini-blesk uprostřed ikony
  if (charging) {
    const uint16_t bolt = COL_BG;
    const int bx = x + 12;
    cv->drawLine(bx + 1, cy - 5, bx - 3, cy,     bolt);
    cv->drawLine(bx - 3, cy,     bx + 2, cy,     bolt);
    cv->drawLine(bx + 2, cy,     bx - 2, cy + 5, bolt);
    cv->drawLine(bx + 2, cy - 5, bx - 2, cy,     COL_TEXT);
    cv->drawLine(bx - 2, cy,     bx + 3, cy,     COL_TEXT);
    cv->drawLine(bx + 3, cy,     bx - 1, cy + 5, COL_TEXT);
  }
}

uint16_t batteryColor(const HwPowerInfo& pw) {
  if (!pw.batteryConnected) return COL_TEXT_DIM;
  if (pw.charging)          return COL_ACCENT;
  if (pw.batteryPct <= 15)  return COL_ERR;
  if (pw.batteryPct <= 25)  return COL_WARN;
  if (pw.chargeDone)        return COL_OK;
  return COL_TEXT;
}

void drawIconGrid(Arduino_Canvas* cv, int cx, int cy, uint16_t col) {
  // 2×2 zaoblené čtverečky (ikona REŽIM)
  cv->fillRoundRect(cx - 7, cy - 7, 6, 6, 1, col);
  cv->fillRoundRect(cx + 1, cy - 7, 6, 6, 1, col);
  cv->fillRoundRect(cx - 7, cy + 1, 6, 6, 1, col);
  cv->fillRoundRect(cx + 1, cy + 1, 6, 6, 1, col);
}

void drawIconSparkle(Arduino_Canvas* cv, int cx, int cy, uint16_t col) {
  // Čtyřcípá hvězdička (ikona MOTIVY)
  cv->drawFastVLine(cx, cy - 7, 15, col);
  cv->drawFastHLine(cx - 7, cy, 15, col);
  cv->fillRect(cx - 2, cy - 2, 5, 5, col);
  cv->drawPixel(cx - 3, cy - 3, col);
  cv->drawPixel(cx + 3, cy - 3, col);
  cv->drawPixel(cx - 3, cy + 3, col);
  cv->drawPixel(cx + 3, cy + 3, col);
}

void drawIconPower(Arduino_Canvas* cv, int cx, int cy, uint16_t col) {
  // Symbol vypínače (otevřený kruh + horní svislá čárka)
  cv->drawArc(cx, cy + 1, 6, 7, 305, 235, col);
  cv->fillRect(cx - 1, cy - 7, 3, 8, col);
}

void drawIconInfo(Arduino_Canvas* cv, int cx, int cy, uint16_t col) {
  // Kroužek s písmenem "i"
  cv->drawCircle(cx, cy, 7, col);
  cv->fillRect(cx - 1, cy - 4, 2, 2, col);
  cv->fillRect(cx - 1, cy - 1, 2, 5, col);
}

void drawIconMinus(Arduino_Canvas* cv, int cx, int cy, uint16_t col) {
  cv->fillRoundRect(cx - 10, cy - 2, 21, 4, 2, col);
}

void drawIconPlus(Arduino_Canvas* cv, int cx, int cy, uint16_t col) {
  cv->fillRoundRect(cx - 10, cy - 2, 21, 4, 2, col);
  cv->fillRoundRect(cx - 2, cy - 10, 4, 21, 2, col);
}

void drawRoundBtn(Arduino_Canvas* cv, int x, int y, int w, int h,
                  const char* label, bool active = false,
                  uint16_t borderCol = COL_CARD_BORDER,
                  const SmoothFont& font = fontMenu19,
                  uint16_t fillOverride = 0xFFFF) {
  const uint16_t fill = (fillOverride != 0xFFFF) ? fillOverride : (active ? COL_CARD_ACTIVE : COL_CARD);
  const uint16_t bdr  = active ? COL_ACCENT : borderCol;
  cv->fillRoundRect(x, y, w, h, 15, fill);
  cv->drawRoundRect(x, y, w, h, 15, bdr);

  char up[48];
  toUpperCs(label, up, sizeof(up));
  const SmoothFont& f = pickFitFont(font, up, w - 14);
  drawTextMid(cv, f, up, x + w / 2, y + h / 2, COL_TEXT);
}

// Spodní tlačítko s ikonou nahoře a výrazným textem (VELKÁ PÍSMENA) dole
void drawNavBtn(Arduino_Canvas* cv, int x, int y, int w, int h,
                const char* label, uint8_t iconId, bool active,
                uint16_t accentCol = COL_ACCENT, uint16_t fillCol = 0xFFFF) {
  const uint16_t fill = (fillCol != 0xFFFF) ? fillCol : (active ? COL_CARD_ACTIVE : COL_CARD);
  const uint16_t bdr  = active ? accentCol : COL_CARD_BORDER;
  const uint16_t ic   = active ? accentCol : COL_TEXT_DIM;

  cv->fillRoundRect(x, y, w, h, 16, fill);
  cv->drawRoundRect(x, y, w, h, 16, bdr);

  const int cx = x + w / 2;
  const int iy = y + 18;
  switch (iconId) {
    case 0: drawIconGrid(cv, cx, iy, ic);    break;
    case 1: drawIconSparkle(cv, cx, iy, ic); break;
    case 2: drawIconPower(cv, cx, iy, ic);   break;
    case 3: drawIconInfo(cv, cx, iy, ic);    break;
  }

  char up[24];
  toUpperCs(label, up, sizeof(up));
  const SmoothFont& f = pickFitFont(fontBadge16, up, w - 10);
  drawTextMid(cv, f, up, cx, y + h - 14, COL_TEXT);
}

// ─── Horní stavová lišta (odsazená od zaoblených rohů) ───────────────────────
void drawTopBar(Arduino_Canvas* cv) {
  constexpr int BAR_CY = 22;

  // Vlevo: Wi-Fi ikona + ikona a procento baterie v bezpečné zóně (x >= 48)
  const WifiSetup::State ws = WifiSetup::state();
  uint16_t wifiCol = COL_WARN;
  if (ws == WifiSetup::State::Connected) {
    wifiCol = COL_OK;
  } else if (ws == WifiSetup::State::AccessPoint) {
    wifiCol = COL_WARN;
  } else {
    wifiCol = COL_TEXT_DIM;
  }
  drawWifiIcon(cv, TOP_PAD_X + 12, BAR_CY, wifiCol);

  const HwPowerInfo& pwr = hwPower();
  const uint16_t batCol = batteryColor(pwr);
  drawBatteryIcon(cv, TOP_PAD_X + 32, BAR_CY, pwr.batteryPct, pwr.charging,
                  pwr.batteryConnected, batCol);
  char batTxt[12];
  if (pwr.batteryConnected) {
    snprintf(batTxt, sizeof(batTxt), "%d%%", pwr.batteryPct);
  } else {
    snprintf(batTxt, sizeof(batTxt), "USB");
  }
  drawTextLeftMid(cv, fontBadge16, batTxt, TOP_PAD_X + 64, BAR_CY,
                  (pwr.batteryConnected && pwr.batteryPct <= 25 && !pwr.charging) ? batCol : COL_TEXT_DIM);

  // Uprostřed: datum a čas (větší a tučnější, opticky přesně na středu)
  struct tm local;
  char timeBuf[24] = "--:--";
  if (TimeSync::now(&local)) {
    snprintf(timeBuf, sizeof(timeBuf), "%02d.%02d. %02d:%02d",
             local.tm_mday, local.tm_mon + 1, local.tm_hour, local.tm_min);
  }
  drawTextMid(cv, pickFitFont(fontMenu19, timeBuf, 146), timeBuf, 240, BAR_CY, COL_TEXT);

  // Vpravo: stav BLE závěsu jako čitelný štítek v kapitálkách (končí na x = 432)
  const FairyBle::State bs = FairyBle::state();
  uint16_t bleCol = COL_TEXT_DIM;
  uint16_t bleBg  = COL_CARD;
  const char* bleTxt = "VYP";
  switch (bs) {
    case FairyBle::State::Disabled:   bleCol = COL_TEXT_DIM; bleBg = COL_CARD;        bleTxt = "BLE VYP"; break;
    case FairyBle::State::Ready:      bleCol = COL_OK;       bleBg = COL_OK_BG;       bleTxt = "ZÁVĚS";   break;
    case FairyBle::State::Sending:    bleCol = COL_ACCENT;   bleBg = COL_CARD_ACTIVE; bleTxt = "POSÍLÁM"; break;
    case FairyBle::State::Scanning:   bleCol = COL_WARN;     bleBg = COL_WARN_BG;     bleTxt = "HLEDÁM";  break;
    case FairyBle::State::Connecting: bleCol = COL_WARN;     bleBg = COL_WARN_BG;     bleTxt = "PŘIPOJ."; break;
    case FairyBle::State::Backoff:    bleCol = COL_ERR;      bleBg = COL_ERR_BG;      bleTxt = "ODPOJ.";  break;
    case FairyBle::State::Idle:       bleCol = COL_TEXT_DIM; bleBg = COL_CARD;        bleTxt = "ČEKÁM";   break;
  }

  const int tw = smoothTextWidth(fontBadge16, bleTxt);
  const int pw = tw + 26;
  const int px = (480 - TOP_PAD_X) - pw;
  cv->fillRoundRect(px, 8, pw, 28, 14, bleBg);
  cv->drawRoundRect(px, 8, pw, 28, 14, dim565(bleCol, 1));
  cv->fillCircle(px + 11, BAR_CY, 4, bleCol);
  drawTextLeftMid(cv, fontBadge16, bleTxt, px + 20, BAR_CY, COL_TEXT);

  cv->drawFastHLine(44, 42, 392, COL_DIVIDER);
}

// ─── Kontextový informační řádek pod náhledem ────────────────────────────────
void buildContextLine(char* out, size_t cap) {
  if (s_toast[0] && (int32_t)(s_toastUntilMs - millis()) > 0) {
    toUpperCs(s_toast, out, cap);
    return;
  }
  s_toast[0] = '\0';

  if (WifiSetup::apActive()) {
    snprintf(out, cap, "NASTAV WI-FI: %s", WifiSetup::apSsid());
    return;
  }

  const Settings::Values cfg = Settings::get();
  const Station::Mode mode = Station::mode();

  if (Station::nightNow() && (cfg.nightMode == 3 || cfg.nightAction == 1)) {
    if (cfg.nightMode == 3) {
      int rise = 0, set = 0;
      if (Station::sunTimesToday(&rise, &set)) {
        snprintf(out, cap, "ZHASNUTO · ZÁPAD %02d:%02d", (set / 60) % 24, set % 60);
      } else {
        snprintf(out, cap, "ZHASNUTO (PLÁN)");
      }
    } else {
      snprintf(out, cap, "ZHASNUTO (NOC)");
    }
    return;
  }

  if (mode == Station::Mode::Motif) {
    char mname[32] = "";
    char mup[36] = "";
    Motifs::name(Station::currentMotif(), LANG_CS, mname, sizeof(mname));
    toUpperCs(mname[0] ? mname : "—", mup, sizeof(mup));
    snprintf(out, cap, "MOTIV · %s%s", mup, cfg.motifCycle ? " (STŘÍDÁNÍ)" : "");
    return;
  }

  SkyData::State& sd = SkyData::lock();
  bool planeNear = sd.planeNearby;
  char cs[12];
  strncpy(cs, sd.plane.callsign, sizeof(cs) - 1);
  cs[sizeof(cs) - 1] = '\0';
  float planeKm = sd.plane.distKm;
  bool hasForecast = sd.forecast.valid;
  float tempC = sd.forecast.temp;
  bool rainNear = sd.rain.nearby;
  float rainKm = sd.rain.nearestKm;
  SkyData::unlock();

  const bool autoActive = (mode == Station::Mode::Auto) && !(Station::nightNow() && cfg.nightClockOnly);
  if (planeNear && ((autoActive && cfg.autoPlane != 2) || mode == Station::Mode::Plane)) {
    snprintf(out, cap, "LETADLO %s · %.0f KM", cs[0] ? cs : "—", planeKm);
  } else if (rainNear && (autoActive || mode == Station::Mode::Radar)) {
    snprintf(out, cap, "RADAR · SRÁŽKY %.0f KM", rainKm);
  } else if (hasForecast && (mode == Station::Mode::Forecast || autoActive)) {
    snprintf(out, cap, "%s · %.0f °C", modeLabelCs(mode), tempC);
  } else {
    char ip[24] = "";
    WifiSetup::ipText(ip, sizeof(ip));
    snprintf(out, cap, "%s · %s", modeLabelCs(mode), ip[0] ? ip : "OFFLINE");
  }
}

// ─── Obrazovka 1: Hlavní (živý 20x20 náhled + jas + 4 ikonová tlačítka) ─────
void drawMainPage(Arduino_Canvas* cv) {
  // Živý 20x20 náhled závěsu (258x258 px, centrováno, y = 47..305)
  constexpr int CELL = 12;
  constexpr int GW = CURTAIN_W * CELL + 18;  // 258
  constexpr int GH = CURTAIN_H * CELL + 18;  // 258
  constexpr int GX = (480 - GW) / 2;         // 111
  constexpr int GY = 47;

  cv->fillRoundRect(GX, GY, GW, GH, 18, COL_PREVIEW_BG);
  cv->drawRoundRect(GX, GY, GW, GH, 18, COL_CARD_BORDER);

  Frame cur;
  const bool hasFrame = Station::currentFrame(&cur);
  drawLedMatrixFast(cv, GX, GY, CELL, cur, hasFrame);

  // Kontextová pilulka pod náhledem (y = 310..340, cy = 325)
  char ctx[64];
  buildContextLine(ctx, sizeof(ctx));
  const SmoothFont& ctxFont = pickFitFont(fontBadge16, ctx, 386);
  const int cw = smoothTextWidth(ctxFont, ctx);
  const int pillW = (cw + 30 < 414) ? (cw + 30) : 414;
  const int pillX = (480 - pillW) / 2;
  cv->fillRoundRect(pillX, 310, pillW, 30, 15, COL_CARD);
  drawTextMid(cv, ctxFont, ctx, 240, 325, COL_TEXT);

  // Řádek jasu závěsu (y = 346..396, h = 50, cy = 371, šířka x = 26..454)
  const Settings::Values cfg = Settings::get();
  const bool useNightBri = Station::nightNow() && cfg.nightMode != 3;
  const uint8_t br = useNightBri ? cfg.brightNight : cfg.brightDay;

  // Tlačítko "-"
  cv->fillRoundRect(MID_X0, 346, 58, 50, 15, COL_CARD);
  cv->drawRoundRect(MID_X0, 346, 58, 50, 15, COL_CARD_BORDER);
  drawIconMinus(cv, MID_X0 + 29, 371, COL_TEXT);

  // Tlačítko "+"
  cv->fillRoundRect(MID_X0 + MID_W - 58, 346, 58, 50, 15, COL_CARD);
  cv->drawRoundRect(MID_X0 + MID_W - 58, 346, 58, 50, 15, COL_CARD_BORDER);
  drawIconPlus(cv, MID_X0 + MID_W - 29, 371, COL_TEXT);

  // Lišta jasu uprostřed (x = 94..386, šířka 292, výška 50)
  constexpr int BX = 94;
  constexpr int BW = 292;
  cv->fillRoundRect(BX, 346, BW, 50, 15, COL_CARD);
  cv->drawRoundRect(BX, 346, BW, 50, 15, COL_CARD_BORDER);
  int fillW = (int)((long)(br) * (BW - 8L) / 100L);
  if (fillW < 18) fillW = 18;
  if (fillW > BW - 8) fillW = BW - 8;
  cv->fillRoundRect(BX + 4, 350, fillW, 42, 11, COL_CARD_ACTIVE);
  char brTxt[24];
  snprintf(brTxt, sizeof(brTxt), "JAS %u %%", (unsigned)br);
  drawTextMid(cv, fontButton22, brTxt, 240, 371, COL_TEXT);

  // Spodní 4 tlačítka s ikonami v bezpečné zóně pro kulaté rohy (x = 40..440, y = 403..461)
  // 4 × 94 px + 3 × 8 px = 400 px
  constexpr int NW = 94;
  constexpr int NG = 8;
  drawNavBtn(cv, BOT_X0 + 0 * (NW + NG), BOT_Y, NW, BOT_H, "REŽIM",  0, false);
  drawNavBtn(cv, BOT_X0 + 1 * (NW + NG), BOT_Y, NW, BOT_H, "MOTIVY", 1, Station::mode() == Station::Mode::Motif);
  drawNavBtn(cv, BOT_X0 + 2 * (NW + NG), BOT_Y, NW, BOT_H,
             cfg.fairyEnabled ? "ZÁVĚS" : "VYPNUTO", 2, cfg.fairyEnabled,
             cfg.fairyEnabled ? COL_OK : COL_WARN,
             cfg.fairyEnabled ? COL_OK_BG : COL_CARD);
  drawNavBtn(cv, BOT_X0 + 3 * (NW + NG), BOT_Y, NW, BOT_H, "INFO",   3, false);
}

// ─── Obrazovka 2: Výběr režimu ───────────────────────────────────────────────
void drawModesPage(Arduino_Canvas* cv) {
  drawTextMid(cv, fontTitle24, "VÝBĚR REŽIMU", 240, 68, COL_TEXT);

  const Station::Mode cur = Station::mode();
  static const Station::Mode order[7] = {
    Station::Mode::Auto,
    Station::Mode::Clock,
    Station::Mode::Plane,
    Station::Mode::Radar,
    Station::Mode::Forecast,
    Station::Mode::Rotate,
    Station::Mode::Motif,
  };

  // Bezpečná šířka x = 26..454 (428 px = 2 × 208 + 12)
  for (int i = 0; i < 7; i++) {
    const int col = i % 2;
    const int row = i / 2;
    const int x = MID_X0 + col * 220;
    const int y = 92 + row * 74;
    const int w = (i == 6) ? MID_W : 208;
    drawRoundBtn(cv, x, y, w, 62, modeLabelCs(order[i]), cur == order[i],
                 COL_CARD_BORDER, fontButton22);
  }

  drawRoundBtn(cv, 140, BOT_Y, 200, BOT_H, "ZPĚT", false, COL_CARD_BORDER, fontButton22);
}

// ─── Obrazovka 3: Výběr motivů ───────────────────────────────────────────────
int collectMotifIds(uint16_t* ids, int cap) {
  int n = 0;
  for (uint16_t i = 0; i < Motifs::builtinCount() && n < cap; i++) {
    ids[n++] = i;
  }
  for (uint16_t i = 0; i < Motifs::USER_MAX && n < cap; i++) {
    uint16_t id = Motifs::USER_BASE + i;
    if (Motifs::exists(id) && n < cap) ids[n++] = id;
  }
  return n;
}

void drawMotifsPage(Arduino_Canvas* cv) {
  uint16_t ids[48];
  const int total = collectMotifIds(ids, 48);
  constexpr int PER_PAGE = 8;
  const int pages = (total + PER_PAGE - 1) / PER_PAGE;
  if (s_motifPage >= pages && pages > 0) s_motifPage = pages - 1;

  char title[36];
  snprintf(title, sizeof(title), "MOTIVY (%u/%d)", (unsigned)(s_motifPage + 1), pages > 0 ? pages : 1);
  drawTextMid(cv, fontTitle24, title, 240, 68, COL_TEXT);

  const Settings::Values cfg = Settings::get();
  const uint16_t curId = Station::currentMotif();
  const bool inMotifMode = (Station::mode() == Station::Mode::Motif);

  const int start = s_motifPage * PER_PAGE;
  for (int i = 0; i < PER_PAGE; i++) {
    const int idx = start + i;
    if (idx >= total) break;
    const int col = i % 2;
    const int row = i / 2;
    const int x = MID_X0 + col * 220;
    const int y = 92 + row * 72;
    char nm[32] = "";
    Motifs::name(ids[idx], LANG_CS, nm, sizeof(nm));
    const bool active = inMotifMode && !cfg.motifCycle && (curId == ids[idx]);
    drawRoundBtn(cv, x, y, 208, 60, nm[0] ? nm : "MOTIV", active, COL_CARD_BORDER, fontMenu19);
  }

  // Spodní lišta v bezpečné zóně x = 40..440 (400 px): < (62) | STŘÍDAT (126) | > (62) | ZPĚT (126) + 3×8
  drawRoundBtn(cv, BOT_X0,       BOT_Y, 62,  BOT_H, "<", false, COL_CARD_BORDER, fontTitle24);
  drawRoundBtn(cv, BOT_X0 + 70,  BOT_Y, 126, BOT_H, cfg.motifCycle ? "STŘÍDAT •" : "STŘÍDAT",
               inMotifMode && cfg.motifCycle, COL_CARD_BORDER, fontMenu19);
  drawRoundBtn(cv, BOT_X0 + 204, BOT_Y, 62,  BOT_H, ">", false, COL_CARD_BORDER, fontTitle24);
  drawRoundBtn(cv, BOT_X0 + 274, BOT_Y, 126, BOT_H, "ZPĚT", false, COL_CARD_BORDER, fontButton22);
}

// ─── Obrazovka 4: Kreslení prstem 20x20 ──────────────────────────────────────
static const uint8_t kPalette[10] = {
  PX_RED, PX_ORANGE, PX_YELLOW, PX_GREEN, PX_CYAN,
  PX_BLUE, PX_PURPLE, PX_PINK, PX_WHITE, PX_OFF
};

void drawEditorPage(Arduino_Canvas* cv) {
  if (!s_drawInited) {
    if (!Station::currentFrame(&s_drawFrame)) s_drawFrame.clear(PX_OFF);
    s_drawInited = true;
  }

  // Mřížka 20x20: 280x280 px (buňka 14x14) na x=100, y=52
  constexpr int GX = 100;
  constexpr int GY = 52;
  constexpr int CELL = 14;
  cv->fillRoundRect(GX - 6, GY - 6, CURTAIN_W * CELL + 12, CURTAIN_H * CELL + 12, 12, COL_PREVIEW_BG);
  cv->drawRoundRect(GX - 6, GY - 6, CURTAIN_W * CELL + 12, CURTAIN_H * CELL + 12, 12, COL_CARD_BORDER);

  for (int y = 0; y < CURTAIN_H; y++) {
    for (int x = 0; x < CURTAIN_W; x++) {
      const uint8_t c = s_drawFrame.get(x, y);
      const int rx = GX + x * CELL;
      const int ry = GY + y * CELL;
      if (c == PX_OFF) {
        cv->fillRect(rx + 1, ry + 1, CELL - 2, CELL - 2, 0x0841);
      } else {
        cv->fillRect(rx + 1, ry + 1, CELL - 2, CELL - 2, curtainByteToRgb565(c));
      }
    }
  }

  // Paleta 10 barev v bezpečné šířce x = 30..450 (krok 42 px, dlaždice 36x36)
  for (int i = 0; i < 10; i++) {
    const int bx = 33 + i * 42;
    const int by = 350;
    const uint16_t rgb = (kPalette[i] == PX_OFF) ? COL_LED_OFF : curtainByteToRgb565(kPalette[i]);
    cv->fillRoundRect(bx, by, 36, 36, 9, rgb);
    if (kPalette[i] == PX_OFF) {
      cv->drawLine(bx + 8, by + 8, bx + 28, by + 28, COL_ERR);
      cv->drawLine(bx + 28, by + 8, bx + 8, by + 28, COL_ERR);
    }
    if (s_drawColor == kPalette[i]) {
      cv->drawRoundRect(bx - 2, by - 2, 40, 40, 11, COL_TEXT);
      cv->drawRoundRect(bx - 1, by - 1, 38, 38, 10, COL_TEXT);
    }
  }

  // Spodní akce v bezpečné zóně x = 40..440 (4 × 94 + 3 × 8 = 400)
  constexpr int NW = 94;
  constexpr int NG = 8;
  drawRoundBtn(cv, BOT_X0 + 0 * (NW + NG), BOT_Y, NW, BOT_H, "SMAZAT", false, COL_CARD_BORDER, fontMenu19);
  drawRoundBtn(cv, BOT_X0 + 1 * (NW + NG), BOT_Y, NW, BOT_H, "POSLAT", true,  COL_ACCENT,      fontMenu19);
  drawRoundBtn(cv, BOT_X0 + 2 * (NW + NG), BOT_Y, NW, BOT_H, "ULOŽIT", false, COL_OK,          fontMenu19, COL_OK_BG);
  drawRoundBtn(cv, BOT_X0 + 3 * (NW + NG), BOT_Y, NW, BOT_H, "ZPĚT",   false, COL_CARD_BORDER, fontMenu19);
}

// ─── Obrazovka 5: Info, Web editor a nastavení displeje ──────────────────────
void drawInfoPage(Arduino_Canvas* cv) {
  drawTextMid(cv, fontTitle24, "WEB A NASTAVENÍ", 240, 64, COL_TEXT);

  // Karta s webovou adresou, BLE a baterií (x = 26..454, y = 84..204)
  cv->fillRoundRect(MID_X0, 84, MID_W, 120, 16, COL_CARD);
  cv->drawRoundRect(MID_X0, 84, MID_W, 120, 16, COL_CARD_BORDER);

  char line1[64], line2[64], line3[64], line4[64];
  const Settings::Values cfg = Settings::get();
  if (WifiSetup::apActive()) {
    snprintf(line1, sizeof(line1), "AP WI-FI: %s", WifiSetup::apSsid());
    snprintf(line2, sizeof(line2), "http://192.168.4.1/");
  } else {
    char ip[24] = "";
    WifiSetup::ipText(ip, sizeof(ip));
    snprintf(line1, sizeof(line1), "http://%s/", ip[0] ? ip : "nepřipojeno");
    snprintf(line2, sizeof(line2), "http://%s.local/", cfg.hostname);
  }
  char bleUp[20];
  toUpperCs(FairyBle::stateName(FairyBle::state()), bleUp, sizeof(bleUp));
  snprintf(line3, sizeof(line3), "BLE: %s · %s",
           bleUp, cfg.fairyMac[0] ? cfg.fairyMac : "AUTO");

  const HwPowerInfo& pw = hwPower();
  uint16_t batLineCol = COL_TEXT_DIM;
  if (!pw.pmuOnline) {
    snprintf(line4, sizeof(line4), "NAPÁJENÍ: USB");
  } else if (pw.batteryConnected) {
    const char* st = pw.charging ? "NABÍJÍ SE"
                   : (pw.chargeDone ? "NABITO (USB)"
                   : (pw.usbPresent ? "USB" : "NA BATERII"));
    const int mv = (pw.batteryMv > 0) ? pw.batteryMv : 0;
    snprintf(line4, sizeof(line4), "BATERIE: %d %% (%d,%02d V) · %s",
             pw.batteryPct, mv / 1000, (mv % 1000) / 10, st);
    batLineCol = (pw.charging || pw.batteryPct <= 25) ? batteryColor(pw) : COL_OK;
  } else {
    snprintf(line4, sizeof(line4), "NAPÁJENÍ: USB (BEZ BATERIE)");
  }

  drawTextLeftMid(cv, pickFitFont(fontMenu19, line1, MID_W - 32),  line1, MID_X0 + 16, 102, COL_ACCENT);
  drawTextLeftMid(cv, pickFitFont(fontSmall16, line2, MID_W - 32), line2, MID_X0 + 16, 129, COL_TEXT);
  drawTextLeftMid(cv, pickFitFont(fontBadge16, line3, MID_W - 32), line3, MID_X0 + 16, 156, COL_TEXT_DIM);
  drawTextLeftMid(cv, pickFitFont(fontBadge16, line4, MID_W - 32), line4, MID_X0 + 16, 183, batLineCol);

  // Řada akcí (y = 214..272, h = 58, 3 × 136 + 2 × 10 = 428)
  drawRoundBtn(cv, MID_X0,       214, 136, 58, "KRESLIT",    false, COL_ACCENT,      fontMenu19);
  drawRoundBtn(cv, MID_X0 + 146, 214, 136, 58, "TEST BAREV", false, COL_CARD_BORDER, fontMenu19);
  drawRoundBtn(cv, MID_X0 + 292, 214, 136, 58, "ZNOVU BLE",  false, COL_CARD_BORDER, fontMenu19);

  // Řada nastavení AMOLED (y = 282..340, h = 58)
  char bTxt[24];
  snprintf(bTxt, sizeof(bTxt), "JAS %u %%", (unsigned)((int)s_prefs.amoledBright * 100 / 255));
  char sTxt[24];
  if (s_prefs.sleepSec == 0) snprintf(sTxt, sizeof(sTxt), "ZHAS: NE");
  else snprintf(sTxt, sizeof(sTxt), "ZHAS %u S", (unsigned)s_prefs.sleepSec);

  drawRoundBtn(cv, MID_X0,       282, 136, 58, bTxt, false, COL_CARD_BORDER, fontMenu19);
  drawRoundBtn(cv, MID_X0 + 146, 282, 136, 58, sTxt, false, COL_CARD_BORDER, fontMenu19);
  drawRoundBtn(cv, MID_X0 + 292, 282, 136, 58, s_prefs.soundOn ? "ZVUK ZAP" : "ZVUK VYP",
               s_prefs.soundOn, COL_CARD_BORDER, fontMenu19);

  // Nápověda pro tlačítka
  const char* hint = "KEY: REŽIM · BOOT: ZÁVĚS · PWR/DLAŇ: DISPLEJ";
  drawTextMid(cv, pickFitFont(fontBadge16, hint, 436), hint, 240, 372, COL_TEXT_DIM);

  drawRoundBtn(cv, 140, BOT_Y, 200, BOT_H, "ZPĚT", false, COL_CARD_BORDER, fontButton22);
}

void render() {
  Arduino_Canvas* cv = hwCanvas();
  if (!cv) return;
  cv->fillScreen(COL_BG);
  drawTopBar(cv);

  switch (s_page) {
    case Page::Main:   drawMainPage(cv);   break;
    case Page::Modes:  drawModesPage(cv);  break;
    case Page::Motifs: drawMotifsPage(cv); break;
    case Page::Draw:   drawEditorPage(cv); break;
    case Page::Info:   drawInfoPage(cv);   break;
  }

  hwFlush();
  s_dirty = false;
  s_urgentDraw = false;
  s_lastDrawMs = millis();
}

void adjustCurtainBrightness(int delta) {
  Settings::Values cfg = Settings::get();
  const bool night = Station::nightNow() && cfg.nightMode != 3;
  int v = night ? cfg.brightNight : cfg.brightDay;
  v += delta;
  if (v < 5) v = 5;
  if (v > 100) v = 100;
  if (night) cfg.brightNight = (uint8_t)v;
  else       cfg.brightDay   = (uint8_t)v;
  Settings::setFast(cfg);
  clickSound(1500, 14);
  s_dirty = true;
  s_urgentDraw = true;
}

void setCurtainBrightnessAbs(int val, bool sound = true) {
  if (val < 5) val = 5;
  if (val > 100) val = 100;
  Settings::Values cfg = Settings::get();
  const bool night = Station::nightNow() && cfg.nightMode != 3;
  const uint8_t cur = night ? cfg.brightNight : cfg.brightDay;
  if (cur == (uint8_t)val) return;
  if (night) cfg.brightNight = (uint8_t)val;
  else       cfg.brightDay   = (uint8_t)val;
  Settings::setFast(cfg);
  if (sound) clickSound(1500, 14);
  s_dirty = true;
}

void toggleCurtainEnabled() {
  Settings::Values cfg = Settings::get();
  cfg.fairyEnabled = !cfg.fairyEnabled;
  Settings::setFast(cfg);
  if (cfg.fairyEnabled) FairyBle::reconnect();
  clickSound(cfg.fairyEnabled ? 1600 : 900, 22);
  setToast(cfg.fairyEnabled ? "Závěs zapnut (BLE)" : "BLE uvolněno pro mobil");
  s_urgentDraw = true;
}

void sleepDisplay() {
  if (!s_displayOn) return;
  hwSetDisplayPower(false);
  s_displayOn = false;
  s_dimmed = false;
}

void handleTouch(const TouchEvent& ev) {
  // Okamžité probuzení zhasnutého displeje už při položení prstu (nečeká na puštění)
  if (!s_displayOn) {
    if (ev.touching || ev.type != TOUCH_NONE) {
      AmoledUI::wake();
      s_urgentDraw = true;
      s_ignoreUntilUp = ev.touching;
    }
    return;
  }

  if (s_ignoreUntilUp) {
    if (!ev.touching) s_ignoreUntilUp = false;
    return;
  }

  if (ev.touching) {
    s_lastInputMs = millis();
    if (s_dimmed) {
      s_dimmed = false;
      hwSetBrightness(s_prefs.amoledBright);
    }
    // Plynulé tažení po liště jasu na hlavní obrazovce
    if (s_page == Page::Main && (s_dragBright || hitRect(ev.curX, ev.curY, 88, 346, 304, 56))) {
      s_dragBright = true;
      int pct = ((ev.curX - 96) * 100) / 288;
      pct = ((pct + 2) / 5) * 5;
      setCurtainBrightnessAbs(pct, false);
    }
    // Kreslení prstem během tahu (na stránce Draw)
    if (s_page == Page::Draw) {
      constexpr int GX = 100;
      constexpr int GY = 52;
      constexpr int CELL = 14;
      if (hitRect(ev.curX, ev.curY, GX, GY, CURTAIN_W * CELL, CURTAIN_H * CELL)) {
        const int x = (ev.curX - GX) / CELL;
        const int y = (ev.curY - GY) / CELL;
        if (s_drawFrame.get(x, y) != s_drawColor) {
          s_drawFrame.set(x, y, s_drawColor);
          s_dirty = true;
        }
      }
    }
  }

  if (ev.type == TOUCH_NONE) return;

  const bool wasDragBright = s_dragBright;
  s_dragBright = false;
  s_lastInputMs = millis();
  if (s_dimmed) {
    s_dimmed = false;
    hwSetBrightness(s_prefs.amoledBright);
  }

  if (wasDragBright) {
    clickSound(1500, 12);
    s_urgentDraw = true;
    return;
  }

  // Swipe doleva/doprava přes náhled na hlavní obrazovce přepíná režim
  if (s_page == Page::Main && ev.y < 345 &&
      (ev.type == TOUCH_SWIPE_LEFT || ev.type == TOUCH_SWIPE_RIGHT)) {
    Station::cycleMode();
    clickSound(1300, 18);
    s_dirty = true;
    s_urgentDraw = true;
    return;
  }

  if (ev.type != TOUCH_TAP && ev.type != TOUCH_LONG_PRESS) return;
  const int x = ev.x;
  const int y = ev.y;
  DEBUG_LOG("UI", "Tap (%d,%d) page=%u", x, y, (unsigned)s_page);
  s_urgentDraw = true;

  switch (s_page) {
    case Page::Main: {
      // Horní pravý štítek BLE -> Info
      if (hitRect(x, y, 310, 0, 170, 48)) {
        s_page = Page::Info;
        clickSound();
        s_dirty = true;
        return;
      }
      // Klepnutí na náhled (velkorysejší oblast včetně rámečku)
      if (hitRect(x, y, 90, 46, 300, 270)) {
        if (Station::mode() == Station::Mode::Motif) {
          Settings::Values cfg = Settings::get();
          cfg.motifCycle = false;
          cfg.motifId = Motifs::next(Station::currentMotif());
          Settings::setFast(cfg);
          clickSound(1500, 16);
        } else {
          s_page = Page::Modes;
          clickSound();
        }
        s_dirty = true;
        return;
      }
      // Jas - / lišta / + (rozšířené dotykové zóny bez mrtvých mezer)
      if (hitRect(x, y, 0, 345, 88, 57))   { adjustCurtainBrightness(-10); return; }
      if (hitRect(x, y, 392, 345, 88, 57)) { adjustCurtainBrightness(+10); return; }
      if (hitRect(x, y, 88, 345, 304, 57)) {
        int pct = ((x - 96) * 100) / 288;
        pct = ((pct + 2) / 5) * 5;
        setCurtainBrightnessAbs(pct, true);
        s_urgentDraw = true;
        return;
      }
      // Spodní 4 tlačítka (bez mrtvých mezer až ke spodní hraně y = 402..480)
      if (y >= 402) {
        if (x < 138)      { s_page = Page::Modes;  clickSound(); s_dirty = true; return; }
        if (x < 240)      { s_page = Page::Motifs; clickSound(); s_dirty = true; return; }
        if (x < 342)      { toggleCurtainEnabled(); return; }
        /* x >= 342 */    { s_page = Page::Info;   clickSound(); s_dirty = true; return; }
      }
      break;
    }

    case Page::Modes: {
      static const Station::Mode order[7] = {
        Station::Mode::Auto, Station::Mode::Clock, Station::Mode::Plane,
        Station::Mode::Radar, Station::Mode::Forecast, Station::Mode::Rotate,
        Station::Mode::Motif,
      };
      for (int i = 0; i < 7; i++) {
        const int col = i % 2;
        const int row = i / 2;
        const int bx = MID_X0 + col * 220 - 5;
        const int by = 92 + row * 74 - 5;
        const int bw = ((i == 6) ? MID_W : 208) + 10;
        if (hitRect(x, y, bx, by, bw, 72)) {
          Station::setMode(order[i]);
          clickSound(1600, 20);
          s_page = Page::Main;
          s_dirty = true;
          return;
        }
      }
      if (y >= 400 && x >= 100 && x <= 380) { s_page = Page::Main; clickSound(); s_dirty = true; return; }
      break;
    }

    case Page::Motifs: {
      uint16_t ids[48];
      const int total = collectMotifIds(ids, 48);
      constexpr int PER_PAGE = 8;
      const int pages = (total + PER_PAGE - 1) / PER_PAGE;
      const int start = s_motifPage * PER_PAGE;

      for (int i = 0; i < PER_PAGE; i++) {
        const int idx = start + i;
        if (idx >= total) break;
        const int col = i % 2;
        const int row = i / 2;
        const int bx = MID_X0 + col * 220 - 5;
        const int by = 92 + row * 72 - 4;
        if (hitRect(x, y, bx, by, 218, 68)) {
          Settings::Values cfg = Settings::get();
          cfg.motifId = ids[idx];
          cfg.motifCycle = false;
          cfg.screenMode = (uint8_t)Station::Mode::Motif;
          Settings::setFast(cfg);
          Station::setMode(Station::Mode::Motif);
          clickSound(1600, 20);
          s_page = Page::Main;
          s_dirty = true;
          return;
        }
      }
      if (y >= 400) {
        if (x < BOT_X0 + 66 && pages > 1) {
          s_motifPage = (s_motifPage == 0) ? (pages - 1) : (s_motifPage - 1);
          clickSound(); s_dirty = true; return;
        }
        if (x >= BOT_X0 + 66 && x < BOT_X0 + 200) {
          Settings::Values cfg = Settings::get();
          cfg.motifCycle = !cfg.motifCycle;
          cfg.screenMode = (uint8_t)Station::Mode::Motif;
          Settings::setFast(cfg);
          Station::setMode(Station::Mode::Motif);
          clickSound(1500, 18);
          s_page = Page::Main;
          s_dirty = true;
          return;
        }
        if (x >= BOT_X0 + 200 && x < BOT_X0 + 270 && pages > 1) {
          s_motifPage = (s_motifPage + 1) % pages;
          clickSound(); s_dirty = true; return;
        }
        if (x >= BOT_X0 + 270) { s_page = Page::Main; clickSound(); s_dirty = true; return; }
      }
      break;
    }

    case Page::Draw: {
      constexpr int GX = 100, GY = 52, CELL = 14;
      if (hitRect(x, y, GX, GY, CURTAIN_W * CELL, CURTAIN_H * CELL)) {
        s_drawFrame.set((x - GX) / CELL, (y - GY) / CELL, s_drawColor);
        s_dirty = true;
        return;
      }
      for (int i = 0; i < 10; i++) {
        if (hitRect(x, y, 30 + i * 42, 346, 42, 48)) {
          s_drawColor = kPalette[i];
          clickSound(1500, 12);
          s_dirty = true;
          return;
        }
      }
      if (y >= 402) {
        if (x < 138) {
          s_drawFrame.clear(PX_OFF);
          clickSound(1000, 20);
          s_dirty = true;
          return;
        }
        if (x < 240) {
          Station::showPreview(s_drawFrame);
          clickSound(1700, 24);
          setToast("Odesláno na závěs (60 s)");
          s_page = Page::Main;
          s_dirty = true;
          return;
        }
        if (x < 342) {
          char nm[24];
          snprintf(nm, sizeof(nm), "Kresba %u", (unsigned)(Motifs::userCount() + 1));
          int id = Motifs::save(-1, nm, s_drawFrame);
          if (id >= 0) {
            Settings::Values cfg = Settings::get();
            cfg.motifId = (uint16_t)id;
            cfg.motifCycle = false;
            cfg.screenMode = (uint8_t)Station::Mode::Motif;
            Settings::setFast(cfg);
            Station::setMode(Station::Mode::Motif);
            clickSound(1800, 26);
            setToast("Motiv uložen");
            s_page = Page::Main;
          } else {
            clickSound(700, 40);
            setToast("Plná paměť motivů (max 16)");
          }
          s_dirty = true;
          return;
        }
        /* x >= 342 */ { s_page = Page::Main; clickSound(); s_dirty = true; return; }
      }
      break;
    }

    case Page::Info: {
      if (hitRect(x, y, MID_X0 - 4, 210, 144, 66)) {
        s_drawInited = false;
        s_page = Page::Draw;
        clickSound(); s_dirty = true; return;
      }
      if (hitRect(x, y, MID_X0 + 142, 210, 144, 66)) {
        Station::showTest();
        clickSound(1600, 20);
        setToast("Test barev (15 s)");
        s_page = Page::Main;
        s_dirty = true;
        return;
      }
      if (hitRect(x, y, MID_X0 + 288, 210, 144, 66)) {
        Settings::Values cfg = Settings::get();
        if (!cfg.fairyEnabled) {
          cfg.fairyEnabled = true;
          Settings::setFast(cfg);
        }
        FairyBle::reconnect();
        clickSound(1400, 20);
        setToast("Znovu připojuji BLE…");
        s_page = Page::Main;
        s_dirty = true;
        return;
      }
      if (hitRect(x, y, MID_X0 - 4, 278, 144, 66)) {
        if (s_prefs.amoledBright < 120)      s_prefs.amoledBright = 160;
        else if (s_prefs.amoledBright < 210) s_prefs.amoledBright = 255;
        else                                 s_prefs.amoledBright = 90;
        hwSetBrightness(s_prefs.amoledBright);
        saveUiPrefsDeferred();
        clickSound(); s_dirty = true; return;
      }
      if (hitRect(x, y, MID_X0 + 142, 278, 144, 66)) {
        if (s_prefs.sleepSec == 30)       s_prefs.sleepSec = 60;
        else if (s_prefs.sleepSec == 60)  s_prefs.sleepSec = 300;
        else if (s_prefs.sleepSec == 300) s_prefs.sleepSec = 0;
        else                              s_prefs.sleepSec = 30;
        saveUiPrefsDeferred();
        clickSound(); s_dirty = true; return;
      }
      if (hitRect(x, y, MID_X0 + 288, 278, 144, 66)) {
        s_prefs.soundOn = !s_prefs.soundOn;
        saveUiPrefsDeferred();
        clickSound(); s_dirty = true; return;
      }
      if (y >= 398 && x >= 100 && x <= 380) { s_page = Page::Main; clickSound(); s_dirty = true; return; }
      break;
    }
  }
}

}  // namespace

namespace AmoledUI {

void begin() {
  initHueLut();
  loadUiPrefs();
  hwSetBrightness(s_prefs.amoledBright);
  hwSetDisplayPower(true);
  s_displayOn = true;
  s_dimmed = false;
  s_lastInputMs = millis();
  s_dirty = true;
  render();
}

void wake() {
  s_lastInputMs = millis();
  if (!s_displayOn) {
    hwSetDisplayPower(true);
    s_displayOn = true;
  }
  s_dimmed = false;
  hwSetBrightness(s_prefs.amoledBright);
  s_dirty = true;
}

void invalidate() {
  s_dirty = true;
}

void loop() {
  hwUpdate();

  if (hwTakePalmCover()) {
    if (s_displayOn) sleepDisplay();
    return;
  }
  if (hwTakePowerKeyShortPress()) {
    if (s_displayOn) sleepDisplay();
    else wake();
    return;
  }

  if (hwBtnUser().wasPressed()) {
    if (!s_displayOn) {
      wake();
    } else {
      s_lastInputMs = millis();
      if (s_page != Page::Main) s_page = Page::Main;
      else Station::cycleMode();
      clickSound(1400, 18);
      s_dirty = true;
      s_urgentDraw = true;
    }
  }

  if (hwBtnBoot().wasPressed()) {
    if (!s_displayOn) {
      wake();
    } else {
      s_lastInputMs = millis();
      toggleCurtainEnabled();
    }
  }

  handleTouch(hwTouch());

  const uint32_t now = millis();
  flushUiPrefsIfDue(now);

  if (s_displayOn && s_prefs.sleepSec > 0) {
    const uint32_t idleMs = now - s_lastInputMs;
    const uint32_t limitMs = (uint32_t)s_prefs.sleepSec * 1000UL;
    if (idleMs >= limitMs) {
      sleepDisplay();
      return;
    }
    if (!s_dimmed && limitMs > 5000 && idleMs >= limitMs - 5000) {
      s_dimmed = true;
      hwSetBrightness(s_prefs.amoledBright / 4);
    }
  }

  if (!s_displayOn) return;

  // Kontrolu pozadí (snímek, BLE, Wi-Fi, čas, webové změny) stačí dělat každých 50 ms,
  // aby hlavní smyčka nebyla brzděna zbytečnými zámky na každý 1 ms takt.
  if (now - s_lastBgCheckMs >= 50) {
    s_lastBgCheckMs = now;

    Frame f;
    if (Station::currentFrame(&f)) {
      if (!s_hasLastFrame || f != s_lastFrame) {
        s_lastFrame = f;
        s_hasLastFrame = true;
        if (s_page == Page::Main) s_dirty = true;
      }
    }

    const uint8_t bleSt  = (uint8_t)FairyBle::state();
    const uint8_t wifiSt = (uint8_t)WifiSetup::state();
    if (bleSt != s_lastBleState || wifiSt != s_lastWifiState) {
      s_lastBleState  = bleSt;
      s_lastWifiState = wifiSt;
      s_dirty = true;
    }

    // Synchronizace se změnami z webového rozhraní / konzole (jas, zapnutí, režim, motiv)
    {
      const Settings::Values cfg = Settings::get();
      const bool night = Station::nightNow();
      const uint8_t br = (night && cfg.nightMode != 3) ? cfg.brightNight : cfg.brightDay;
      const uint32_t uiState = (uint32_t)br
                             | ((uint32_t)Station::mode() << 8)
                             | ((uint32_t)(cfg.fairyEnabled ? 1u : 0u) << 12)
                             | ((uint32_t)(cfg.motifCycle ? 1u : 0u) << 13)
                             | ((uint32_t)(night ? 1u : 0u) << 14)
                             | ((uint32_t)(Station::currentMotif() & 0x3FFu) << 16);
      if (uiState != s_lastUiState) {
        s_lastUiState = uiState;
        s_dirty = true;
      }
    }

    // Změna stavu baterie / USB napájení z AXP2101
    {
      const HwPowerInfo& pw = hwPower();
      const uint32_t pwrState = (uint32_t)(pw.batteryPct & 0xFF)
                              | ((uint32_t)(pw.pmuOnline ? 1u : 0u) << 8)
                              | ((uint32_t)(pw.batteryConnected ? 1u : 0u) << 9)
                              | ((uint32_t)(pw.usbPresent ? 1u : 0u) << 10)
                              | ((uint32_t)(pw.charging ? 1u : 0u) << 11)
                              | ((uint32_t)(pw.chargeDone ? 1u : 0u) << 12)
                              | ((uint32_t)((pw.batteryMv / 20) & 0x3FFu) << 13);
      if (pwrState != s_lastPwrState) {
        s_lastPwrState = pwrState;
        s_dirty = true;
      }
    }

    struct tm local;
    if (TimeSync::now(&local)) {
      const int32_t curMin = local.tm_yday * 1440 + local.tm_hour * 60 + local.tm_min;
      if (curMin != s_lastMinute) {
        s_lastMinute = curMin;
        s_dirty = true;
      }
    }

    const bool toastNow = s_toast[0] && (int32_t)(s_toastUntilMs - now) > 0;
    if (toastNow != s_toastActive) {
      s_toastActive = toastNow;
      s_dirty = true;
    }
  }

  if (s_dirty && (s_urgentDraw || (now - s_lastDrawMs >= 25))) {
    render();
  }
}

}  // namespace AmoledUI
