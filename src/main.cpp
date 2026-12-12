/**
 * @file    main.cpp
 * @brief   Vánoční LED závěs z Action (Action 3217804 / Hello Fairy 20x20)
 *          ovládaný krabičkou Waveshare ESP32-S3-Touch-AMOLED-2.16.
 *
 * Spojuje jádro ESP32_Fairy_Curtain (BLE ovládání 20x20 závěsu, hodiny,
 * letadla z adsb.fi, počasí Open-Meteo, radar ČHMÚ, knihovna motivů a webový
 * editor na http://esp32-fairy-curtain.local/) s dotykovým 2,16" AMOLED
 * displejem Waveshare (živý náhled 20x20, přepínání režimů, motivů, jasu,
 * kreslení prstem a fyzická tlačítka).
 */
#include "config.h"
#include "debug.h"
#include "settings.h"
#include "fairy_ble.h"
#include "motifs.h"
#include "wifi_setup.h"
#include "web.h"
#include "station.h"
#include "console.h"
#include "health.h"
#include "time_sync.h"
#include "hw_waveshare.h"
#include "amoled_ui.h"

#include <Arduino.h>
#include <esp_system.h>
#include <sys/time.h>

namespace {

bool     s_rtcSyncedFromWeb = false;
uint32_t s_lastRtcSyncMs    = 0;

const char* resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "power on";
    case ESP_RST_SW:       return "software restart";
    case ESP_RST_PANIC:    return "crash (panic)";
    case ESP_RST_BROWNOUT: return "BROWNOUT – supply voltage dropped";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "watchdog";
    default:               return "other";
  }
}

// Načte uložený UTC čas z hardwarových hodin PCF85063, aby hodiny fungovaly
// hned po zapnutí ještě před prvním HTTP/NTP dotazem.
void restoreTimeFromHwRtc() {
  time_t utc = 0;
  if (hwRtcGetUtc(utc) && utc >= 1735689600L) {
    TimeSync::setFromRtc(utc);
    DEBUG_LOG("MAIN", "Čas načten z HW RTC PCF85063");
  }
}

// Jakmile je čas potvrzen ze sítě (NTP / HTTP Date), uloží ho zpět do PCF85063.
void syncHwRtcPeriodic() {
  if (!TimeSync::syncedFromNet()) return;
  const uint32_t nowMs = millis();
  if (s_rtcSyncedFromWeb && (nowMs - s_lastRtcSyncMs < 3600UL * 1000UL)) return;

  const time_t utc = time(nullptr);
  if (utc >= 1735689600L) {
    hwRtcSetUtc(utc);
    s_rtcSyncedFromWeb = true;
    s_lastRtcSyncMs = nowMs;
  }
}

// Bezpečné vypnutí krabičky při kriticky vybité baterii bez USB napájení,
// aby nedošlo k hlubokému vybití LiPo článku (5 s prodleva odfiltruje proudové špičky).
void checkLowBattery() {
  static uint32_t s_lowSinceMs = 0;
  const HwPowerInfo& pw = hwPower();
  const bool critical = pw.pmuOnline && !pw.usbPresent && pw.batteryConnected &&
                        pw.batteryPct <= 2 && pw.batteryMv > 0 && pw.batteryMv < 3350 &&
                        millis() > 5000;
  if (!critical) {
    s_lowSinceMs = 0;
    return;
  }
  if (s_lowSinceMs == 0) {
    s_lowSinceMs = millis();
    return;
  }
  if (millis() - s_lowSinceMs >= 5000) {
    DEBUG_LOG("MAIN", "Kriticky vybitá baterie (%d %%, %d mV) - vypínám krabičku",
              pw.batteryPct, pw.batteryMv);
    hwPowerOff();
  }
}

}  // namespace

void setup() {
  DEBUG_BEGIN();
  DEBUG_LOG("MAIN", "=== %s %s (Waveshare AMOLED 2.16) ===", FW_NAME, FW_VERSION);
  DEBUG_LOG("MAIN", "Reset reason: %s", resetReason());

  // 1. Hardware Waveshare (AMOLED 480x480, dotyk, AXP2101, PCF85063, tlačítka, audio)
  hwInit();

  // 2. Watchdog nakonfigurovat na WDT_TIMEOUT_S dříve, než se spustí úlohy na Core 0
  Health::begin();

  // 3. Jádro Fairy Curtain (nastavení, motivy, stanice, BLE před Wi-Fi)
  Settings::begin();
  Motifs::begin();
  Station::begin();        // velké buffery nejdřív, dokud je heap vcelku (+ TimeSync::begin)
  restoreTimeFromHwRtc();
  FairyBle::begin();       // Bluetooth před Wi-Fi (sdílejí rádio)
  WifiSetup::begin();
  Web::begin();

  // 4. Dotykové AMOLED UI
  AmoledUI::begin();

  Console::begin();
  Health::watchLoop();     // hlídání loopTask až po dokončení inicializace
}

void loop() {
  WifiSetup::loop();
  Web::loop();
  Console::update();
  Station::update();
  AmoledUI::loop();
  Settings::loop();
  syncHwRtcPeriodic();
  checkLowBattery();
  Health::loop();
  delay(1);
}
