#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_v36d5_mode_h_stop_carrier_pure.cpp"
#include <cassert>
#include "../nag_mode_h_variant_pure.h"

int main() {
  assert(nagModeHStopBehaviorValidPure(H_STOP_HARD_PAUSE));
  assert(nagModeHStopBehaviorValidPure(H_STOP_STOCK_CARRIER));
  assert(!nagModeHStopBehaviorValidPure(2));
  assert(!nagModeHUseStopCarrierPure(H_STOP_HARD_PAUSE, true));
  assert(!nagModeHUseStopCarrierPure(H_STOP_STOCK_CARRIER, false));
  assert(nagModeHUseStopCarrierPure(H_STOP_STOCK_CARRIER, true));
  return 0;
}
