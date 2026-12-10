#pragma once
// Wi-Fi access-point timing (pure logic, host-testable):
//   * slow start: start the AP a set time after boot (CAN, BLE and every other
//     feature start normally; only the Wi-Fi radio waits);
//   * hidden SSID: stop broadcasting the SSID a set time after the AP started.
// Profile setup / NVS error mode always starts immediately and stays visible,
// so the device is always recoverable.
#include <stdint.h>

struct WifiApTimingPure {
  bool slowStartEnabled;
  uint16_t startDelayS;  // 0..600
  bool hideEnabled;
  uint16_t hideDelayS;   // 0..3600, counted from AP start
};

static inline WifiApTimingPure wifiApTimingDefaultsPure() {
  WifiApTimingPure t = {};
  t.startDelayS = 30u;
  t.hideDelayS = 300u;
  return t;
}

static inline void wifiApTimingSanitizePure(WifiApTimingPure &t) {
  if (t.startDelayS > 600u) t.startDelayS = 600u;
  if (t.hideDelayS > 3600u) t.hideDelayS = 3600u;
}

// Start delay applies only to a configured vehicle. Profile setup / NVS error
// mode always starts immediately so the device stays recoverable.
static inline uint32_t wifiApStartDelayMsPure(const WifiApTimingPure &t, bool setupMode) {
  if (setupMode || !t.slowStartEnabled) return 0u;
  return (uint32_t)(t.startDelayS > 600u ? 600u : t.startDelayS) * 1000u;
}

static inline bool wifiApHideDuePure(const WifiApTimingPure &t, bool setupMode,
                                     bool apStarted, uint32_t now, uint32_t apStartMs) {
  if (setupMode || !t.hideEnabled || !apStarted) return false;
  return (uint32_t)(now - apStartMs) >= (uint32_t)t.hideDelayS * 1000u;
}
