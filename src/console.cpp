/**
 * @file    console.cpp
 * @brief   Serial Monitor command handler for testing.
 */
#include "console.h"
#include "config.h"
#include "debug.h"
#include "fairy_ble.h"
#include "wifi_setup.h"
#include "hw_waveshare.h"

#include "station.h"
#include <string.h>

#if DEBUG_ENABLED && DEBUG_CONSOLE

namespace {

bool   s_wifiLine = false;
char   s_lineBuf[128];
size_t s_lineLen  = 0;

void printHelp() {
  DEBUG_PRINTLN(F("---------------- Commands ----------------"));
  DEBUG_PRINTLN(F(" m             screen mode: AUTO/CLOCK/PLANE/RADAR/FORECAST/ROTATE/MOTIF"));
  DEBUG_PRINTLN(F(" r             download radar now"));
  DEBUG_PRINTLN(F(" t             test picture on the curtain (15 s)"));
  DEBUG_PRINTLN(F(" c             reconnect the curtain (Bluetooth)"));
  DEBUG_PRINTLN(F(" w SSID PASS   save WiFi credentials and connect (TAB separates SSID with spaces)"));
  DEBUG_PRINTLN(F(" i             system info"));
  DEBUG_PRINTLN(F(" h             this help"));
  DEBUG_PRINTLN(F("------------------------------------------"));
}

void handleWifiLine(char* line) {
  // Trim leading spaces after 'w'
  char* p = line;
  while (*p == ' ' || *p == '\t') p++;
  if (!*p) {
    DEBUG_LOG("CONS", "Usage: w <ssid> <password> (or w <ssid><TAB><password>)");
    return;
  }
  // Prefer TAB separator (allows spaces in SSID), otherwise split on first space
  char* sep = strchr(p, '\t');
  if (!sep) sep = strchr(p, ' ');
  char* ssid = p;
  const char* pass = "";
  if (sep) {
    *sep = '\0';
    pass = sep + 1;
  }
  const size_t slen = strlen(ssid);
  const size_t plen = strlen(pass);
  if (slen == 0 || slen > 32 || plen > 64) {
    DEBUG_LOG("CONS", "Invalid WiFi SSID/password length");
    return;
  }
  DEBUG_LOG("CONS", "Setting WiFi SSID \"%s\" (pass len %u)", ssid, (unsigned)plen);
  WifiSetup::connectTo(ssid, pass);
}

void printInfo() {
  DEBUG_LOG("INFO", "%s %s", FW_NAME, FW_VERSION);
  DEBUG_LOG("INFO", "Chip %s rev %d, %lu MHz",
            ESP.getChipModel(), ESP.getChipRevision(),
            (unsigned long)ESP.getCpuFreqMHz());
  DEBUG_LOG("INFO", "Heap free %lu B (largest %lu B), PSRAM free %lu B",
            (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap(),
            (unsigned long)ESP.getFreePsram());
  {
    char ip[24] = "";
    WifiSetup::ipText(ip, sizeof(ip));
    DEBUG_LOG("INFO", "WiFi: state=%d, ssid=\"%s\", ip=%s, rssi=%d dBm",
              (int)WifiSetup::state(), WifiSetup::staSsid(), ip, WifiSetup::rssi());
  }
  FairyBle::printInfo();
  Station::printInfo();
  uint32_t irqs = 0, reads = 0, hits = 0, taps = 0;
  bool tpOk = false;
  int intPin = -1;
  hwTouchDiag(irqs, reads, hits, taps, tpOk, intPin);
  DEBUG_LOG("INFO", "Touch: %s, TP_INT=%d, irqs=%lu, reads=%lu, hits=%lu, taps=%lu",
            tpOk ? "online" : "OFFLINE", intPin,
            (unsigned long)irqs, (unsigned long)reads,
            (unsigned long)hits, (unsigned long)taps);
  hwPowerRefreshNow();
  const HwPowerInfo& pw = hwPower();
  DEBUG_LOG("INFO", "Power: pmu=%s, usb=%s (%d mV), bat=%s (%d %%, %d mV), chg=%s, done=%s, temp=%d C",
            pw.pmuOnline ? "online" : "OFFLINE",
            pw.usbPresent ? "yes" : "no", pw.vbusMv,
            pw.batteryConnected ? "yes" : "no", pw.batteryPct, pw.batteryMv,
            pw.charging ? "yes" : "no", pw.chargeDone ? "yes" : "no", pw.tempC);
}

bool handleModeKey(char c) {
  switch (c) {
    case 'm': Station::cycleMode();    return true;
    case 'r': Station::refreshRadar(); return true;
    case 't': Station::showTest();     return true;
    case 'c': FairyBle::reconnect();   return true;
  }
  return false;
}

}  // namespace

namespace Console {

void begin() {
  printHelp();
}

void update() {
  int ch;
  while ((ch = Log::read()) >= 0) {             // UART connector or native USB
    const char c = (char)ch;
    if (s_wifiLine) {
      if (c == '\r' || c == '\n') {
        s_lineBuf[s_lineLen] = '\0';
        s_wifiLine = false;
        s_lineLen  = 0;
        handleWifiLine(s_lineBuf);
      } else if (s_lineLen < sizeof(s_lineBuf) - 1) {
        s_lineBuf[s_lineLen++] = c;
      }
      continue;
    }
    if (c == '\r' || c == '\n' || c == ' ') continue;
    if (c == 'w' || c == 'W') {
      s_wifiLine = true;
      s_lineLen  = 0;
      continue;
    }
    if (handleModeKey(c)) continue;
    switch (c) {
      case 'i': printInfo();                        break;
      case 'h': case '?': printHelp();              break;
      default:
        DEBUG_LOG("CONS", "Unknown command '%c', press h for help", c);
        break;
    }
  }
}

}  // namespace Console

#else  // console disabled – empty stubs, removed by the compiler

namespace Console {
  void begin()  {}
  void update() {}
}

#endif
