#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_can_a_rx_mode_pure.cpp"
#include <cassert>
#include <type_traits>
#include "runtime_gate_pure.h"
static_assert(std::is_same<decltype(&canARxReadBatchBudgetPure), uint8_t (*)()>::value,
              "RX policy must not accept retired persisted settings");
static_assert(canARxReadBatchBudgetPure() == 1u, "each frame is processed before the next read");
int main() { assert(canARxReadBatchBudgetPure() == CAN_A_RX_IMMEDIATE); }
