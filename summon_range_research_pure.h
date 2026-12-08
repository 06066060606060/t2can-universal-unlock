#pragma once
#include <stdint.h>
#include <string.h>

// Offline research only. Not included by the firmware and has no CAN I/O.
// The 0x309/0x3DB interpretation must be validated for each physical bus.
struct SummonRangeResearchCoordinates {
  uint8_t bytes[8] = {};
  uint32_t observedMs = 0;
  bool valid = false;
};

// Reconstructed timing only; this function cannot authorize real CAN TX.
static inline bool summonRangeResearchHeartbeatDue(
    bool enabled, bool supported, bool coordinateValid, uint32_t coordinateMs,
    bool stockValid, uint32_t stockMs, uint32_t lastAttemptMs, uint32_t now) {
  return enabled && supported && coordinateValid && stockValid &&
      coordinateMs != 0u && stockMs != 0u &&
      (uint32_t)(now - coordinateMs) <= 3000u &&
      (uint32_t)(now - stockMs) <= 5000u &&
      (uint32_t)(now - lastAttemptMs) >= 100u;
}

static inline bool summonRangeResearchObserve(
    SummonRangeResearchCoordinates &state, uint32_t id, uint8_t dlc,
    bool extended, bool remote, const uint8_t *data, uint32_t now) {
  if (id != 0x309u || dlc != 8u || extended || remote || !data) return false;
  memcpy(state.bytes, data, 8);
  state.observedMs = now;
  state.valid = true;
  return true;
}

// 0|28 and 28|29 are contiguous bits 0..56 in little-endian bit order.
// A successful return means only that an offline candidate was constructed.
static inline bool summonRangeResearchCandidate(
    const SummonRangeResearchCoordinates &state, uint32_t id, uint8_t dlc,
    bool extended, bool remote, const uint8_t *stock, uint32_t now,
    uint8_t *candidate) {
  if (id != 0x3DBu || dlc != 8u || extended || remote || !stock || !candidate ||
      !state.valid || !state.observedMs ||
      (uint32_t)(now - state.observedMs) > 5000u) return false;
  memmove(candidate, stock, 8);
  memcpy(candidate, state.bytes, 7);
  candidate[7] = (uint8_t)((candidate[7] & 0xFEu) | (state.bytes[7] & 1u));
  return true;
}
