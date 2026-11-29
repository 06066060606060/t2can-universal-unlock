#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\can_a_rx_mode_pure.h"
#pragma once
#include <stdint.h>

static constexpr uint8_t CAN_A_RX_IMMEDIATE = 1u;
static inline uint8_t canARxReadBatchBudgetPure(bool = false, uint8_t = CAN_A_RX_IMMEDIATE) {
  return 1u;
}
