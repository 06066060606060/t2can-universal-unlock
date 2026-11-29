#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\runtime_gate_pure.h"
#pragma once
#include <stdint.h>
#include "tesla_can_fields_pure.h"

// can a rx mode pure
static constexpr uint8_t CAN_A_RX_IMMEDIATE = 1u;
static constexpr uint8_t canARxReadBatchBudgetPure() {
  return CAN_A_RX_IMMEDIATE;
}

// runtime gate pure
// Host-testable AP state validity helpers. AP/NOA/manual state remains latched
// until the active topology receives a newer DAS_status frame or the relevant
// CAN recovery boundary invalidates that authorization.
static inline bool dasStateApActivePure(bool valid, uint8_t state4) {
  if (!valid) return false;
  return teslaApStateActivePure(state4);
}

static inline bool dasStateNoaPure(bool valid, uint8_t state4) {
  return valid && state4 == 5;
}

static inline bool dasStateAutosteerPure(bool valid, uint8_t state4) {
  return valid && state4 == 3;
}

static inline bool dasStateManualPure(bool valid, uint8_t state4) {
  if (!valid) return false;
  return state4 == 0 || state4 == 1 || state4 == 2 || state4 == 8 || state4 == 9 || state4 == 14;
}

enum NagSkipReasonPure : uint8_t {
  NAG_SKIP_NONE = 0,
  NAG_SKIP_DISABLED = 1,
  NAG_SKIP_BOOT_DELAY = 2,
  NAG_SKIP_WARMUP = 3,
  NAG_SKIP_SELF_FRAME = 4,
  NAG_SKIP_HANDS_ON = 5,
  NAG_SKIP_AP_INVALID = 6,
  NAG_SKIP_AP_INACTIVE = 7,
  NAG_SKIP_DECISION = 8,
  NAG_SKIP_STOPPED = 9,
  NAG_SKIP_SPEED_STALE = 10
};

static inline NagSkipReasonPure nagEligibilityReasonPure(
    bool enabled, bool bootDelayPassed, bool canSeen, bool isOurs,
    uint8_t handsOnState, bool apStateValid, bool apActive, bool ignoreApState = false) {
  if (!enabled) return NAG_SKIP_DISABLED;
  if (!bootDelayPassed) return NAG_SKIP_BOOT_DELAY;
  if (!canSeen) return NAG_SKIP_WARMUP;
  if (isOurs) return NAG_SKIP_SELF_FRAME;
  if (handsOnState > 1) return NAG_SKIP_HANDS_ON;
  if (!ignoreApState && !apStateValid) return NAG_SKIP_AP_INVALID;
  if (!ignoreApState && !apActive) return NAG_SKIP_AP_INACTIVE;
  return NAG_SKIP_NONE;
}

// Mode H uses exact recent-TX payload matching because WAIT/REFRACTORY can
// preserve arbitrary OEM torque while forcing HO=1. A/B/C keep their proven
// torque-table self-frame heuristic.
static inline bool nagExactRecentTxEchoPure(bool exactEchoMode, bool lastTxValid,
                                             uint32_t ageMs, const uint8_t *rx,
                                             const uint8_t *tx, uint8_t dlc) {
  if (!exactEchoMode || !lastTxValid || !rx || !tx || dlc != 8 || ageMs > 20u) return false;
  for (uint8_t i = 0; i < 8; i++) {
    if (rx[i] != tx[i]) return false;
  }
  return true;
}

static inline uint32_t nagGapMaxUpdatePure(uint32_t previousTxMs, uint32_t nowMs,
                                           uint32_t currentMaxMs) {
  if (previousTxMs == 0) return currentMaxMs;
  const uint32_t gap = (uint32_t)(nowMs - previousTxMs);
  return gap > currentMaxMs ? gap : currentMaxMs;
}

// Tesla Party CAN 0x257 DI_vehicleSpeed: Intel bit 12, length 12,
// factor 0.08 km/h, offset -40 km/h. Raw 4095 is SNA.
static inline bool nagDecodePartySpeedRawPure(const uint8_t *data, uint8_t dlc, uint16_t &rawOut) {
  if (!data || dlc < 3) return false;
  const uint16_t raw = (uint16_t)(((uint16_t)(data[1] >> 4) & 0x0Fu) | ((uint16_t)data[2] << 4));
  if (raw == 0x0FFFu) return false;
  rawOut = raw;
  return true;
}

static inline int32_t nagPartySpeedKphX100Pure(uint16_t raw) {
  // (raw * 0.08 - 40.0) * 100 = raw * 8 - 4000.
  return (int32_t)raw * 8 - 4000;
}

// Model S/X Chassis CAN 0x118 DI_torque2: six bytes, LE bits 16..27.
// Keep the native raw value: (raw * 0.05 - 25) mph; raw 500 is zero.
static inline bool nagDecodeModelSSpeedRawPure(const uint8_t *data, uint8_t dlc,
                                               uint16_t &rawOut) {
  if (!data || dlc != 6u) return false;
  rawOut = (uint16_t)data[2] | ((uint16_t)(data[3] & 0x0Fu) << 8);
  return true;
}
static inline int32_t nagModelSSpeedKphX100Pure(uint16_t raw) {
  // 0.05 mph = 0.0804672 km/h. Round signed hundredths of km/h.
  const int64_t scaled = ((int64_t)raw - 500) * 804672;
  return (int32_t)((scaled + (scaled >= 0 ? 50000 : -50000)) / 100000);
}
static inline uint16_t nagModelSSpeedForMotionGatePure(uint16_t raw) {
  // Existing Mode H variants consume the 0.08 km/h, -40 internal scale.
  // Normalize only their input; telemetry retains the native Model S raw.
  const int32_t scaled = ((int32_t)raw - 500) * 100584;
  const int32_t normalized = 500 +
      (scaled + (scaled >= 0 ? 50000 : -50000)) / 100000;
  return (uint16_t)(normalized < 0 ? 0 : normalized);
}

static inline bool nagPauseAtZeroBlocksPure(bool optionEnabled, bool speedValid,
                                             bool speedFresh, uint16_t raw) {
  return optionEnabled && speedValid && speedFresh && raw == 500u;
}

enum McpTxResultReason : uint8_t {
  MCP_TX_OK = 0,
  MCP_TX_INVALID_MSG = 1,
  MCP_TX_MUTEX_BUSY = 2,
  MCP_TX_MCP_NOT_READY = 3,
  MCP_TX_EPOCH_MISMATCH = 4,
  MCP_TX_FRESH_MASK = 5,
  MCP_TX_SEND_ERROR = 6
};

static inline McpTxResultReason mcpTxResultReasonPure(
    bool msgValid, bool mutexAcquired, bool mcpReady, uint32_t currentEpoch,
    uint8_t freshMask, uint32_t expectedEpoch, bool sendOk) {
  if (!msgValid) return MCP_TX_INVALID_MSG;
  if (!mutexAcquired) return MCP_TX_MUTEX_BUSY;
  if (!mcpReady) return MCP_TX_MCP_NOT_READY;
  if (currentEpoch != expectedEpoch) return MCP_TX_EPOCH_MISMATCH;
  if (freshMask != 0x03u) return MCP_TX_FRESH_MASK;
  if (!sendOk) return MCP_TX_SEND_ERROR;
  return MCP_TX_OK;
}
