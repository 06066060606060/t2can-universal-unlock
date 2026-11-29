#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\blinker_tx_policy_pure.h"
#pragma once

#include <stdint.h>

enum BlinkerTxModePure : uint8_t {
  BLINKER_TX_MODE_SINGLE_PURE = 0,
  BLINKER_TX_MODE_LEGACY_PURE = 1
};

enum BlinkerTxSourcePure : uint8_t {
  BLINKER_TX_SOURCE_NONE_PURE = 0,
  BLINKER_TX_SOURCE_AUTO_PURE = 1,
  BLINKER_TX_SOURCE_S3XY_PURE = 2
};

struct BlinkerTxRequestStatePure {
  uint8_t pendingDir;
  uint8_t pendingSource;
  uint32_t requestedMs;
  uint32_t lastToken[2];
};

struct BlinkerTxConsumeResultPure {
  bool transmit;
  uint8_t dir;
  uint8_t source;
};

struct BlinkerTxModeTransitionPure {
  bool valid;
  uint8_t effectiveMode;
  bool cancelLegacy;
};

static inline bool blinkerTxArmPure(BlinkerTxRequestStatePure &state,
                                    uint8_t dir, uint8_t source,
                                    uint32_t eventToken, uint32_t now) {
  if ((dir != 1 && dir != 2) ||
      (source != BLINKER_TX_SOURCE_AUTO_PURE &&
       source != BLINKER_TX_SOURCE_S3XY_PURE)) {
    return false;
  }
  const uint8_t tokenIndex = (uint8_t)(source - BLINKER_TX_SOURCE_AUTO_PURE);
  if (eventToken != 0 && state.lastToken[tokenIndex] == eventToken) return false;
  if (eventToken != 0) state.lastToken[tokenIndex] = eventToken;
  state.pendingDir = dir;
  state.pendingSource = source;
  state.requestedMs = now;
  return true;
}

static inline BlinkerTxConsumeResultPure blinkerTxConsumeStockPure(
    BlinkerTxRequestStatePure &state, uint32_t now,
    bool physicalStalkIdle, uint32_t timeoutMs) {
  BlinkerTxConsumeResultPure result = {};
  if (state.pendingDir == 0) return result;

  const uint8_t dir = state.pendingDir;
  const uint8_t source = state.pendingSource;
  const uint32_t age = (uint32_t)(now - state.requestedMs);
  state.pendingDir = 0;
  state.pendingSource = BLINKER_TX_SOURCE_NONE_PURE;
  state.requestedMs = 0;
  if (!physicalStalkIdle || age > timeoutMs) return result;

  result.transmit = true;
  result.dir = dir;
  result.source = source;
  return result;
}

static inline uint8_t blinkerTxDefaultModePure(bool isModelYl) {
  // Model YL keeps the stock-synchronized single-TX production default.
  // Every other supported 3/Y profile defaults to the legacy repeated
  // transmitter requested for compatibility with those vehicles.
  return isModelYl ? BLINKER_TX_MODE_SINGLE_PURE
                   : BLINKER_TX_MODE_LEGACY_PURE;
}

static inline bool blinkerTxModeValidPure(uint8_t mode) {
  return mode <= BLINKER_TX_MODE_LEGACY_PURE;
}

static inline uint8_t blinkerTxStoredModePure(uint8_t stored,
                                              bool isModelYl) {
  return blinkerTxModeValidPure(stored)
      ? stored
      : blinkerTxDefaultModePure(isModelYl);
}

static inline BlinkerTxModeTransitionPure blinkerTxModeTransitionPure(
    uint8_t current, uint8_t requested) {
  BlinkerTxModeTransitionPure transition = {};
  if (!blinkerTxModeValidPure(current) ||
      !blinkerTxModeValidPure(requested)) {
    return transition;
  }
  transition.valid = true;
  transition.effectiveMode = requested;
  transition.cancelLegacy = current == BLINKER_TX_MODE_LEGACY_PURE &&
      transition.effectiveMode == BLINKER_TX_MODE_SINGLE_PURE;
  return transition;
}
