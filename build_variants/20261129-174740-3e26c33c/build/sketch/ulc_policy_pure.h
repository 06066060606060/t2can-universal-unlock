#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\ulc_policy_pure.h"
#pragma once
#include <stdint.h>
#include <stddef.h>

static constexpr uint8_t UI_ULC_POLICY_STOCK_PURE = 0xFFu;

static inline uint8_t uiUlcOffHighwayReadRawPure(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 2) return UI_ULC_POLICY_STOCK_PURE;
  return (uint8_t)((data[1] >> 7) & 0x01u);  // bit 15
}

static inline bool ulcPolicyApGateOpenPure(bool selectionActive,
                                            bool dasStateValid, uint8_t dasState4) {
  if (!selectionActive || !dasStateValid) return false;
  return dasState4 == 3u || dasState4 == 4u || dasState4 == 5u || dasState4 == 6u;
}
