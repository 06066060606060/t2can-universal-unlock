#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_v36b22_autolc_bus_target_pure.cpp"
#include <cassert>
#include <cstdint>
#include "auto_lane_change_enable_pure.h"

int main() {
  assert(uiAutoLaneChangeBusTargetValidPure(UI_AUTO_LC_BUS_A_PURE));
  assert(uiAutoLaneChangeBusTargetValidPure(UI_AUTO_LC_BUS_B_PURE));
  assert(uiAutoLaneChangeBusTargetValidPure(UI_AUTO_LC_BUS_BOTH_PURE));
  assert(!uiAutoLaneChangeBusTargetValidPure(0));
  assert(!uiAutoLaneChangeBusTargetValidPure(4));

  assert(uiAutoLaneChangeBusAllowedPure(UI_AUTO_LC_BUS_A_PURE, UI_AUTO_LC_BUS_A_PURE));
  assert(!uiAutoLaneChangeBusAllowedPure(UI_AUTO_LC_BUS_A_PURE, UI_AUTO_LC_BUS_B_PURE));
  assert(!uiAutoLaneChangeBusAllowedPure(UI_AUTO_LC_BUS_B_PURE, UI_AUTO_LC_BUS_A_PURE));
  assert(uiAutoLaneChangeBusAllowedPure(UI_AUTO_LC_BUS_B_PURE, UI_AUTO_LC_BUS_B_PURE));
  assert(uiAutoLaneChangeBusAllowedPure(UI_AUTO_LC_BUS_BOTH_PURE, UI_AUTO_LC_BUS_A_PURE));
  assert(uiAutoLaneChangeBusAllowedPure(UI_AUTO_LC_BUS_BOTH_PURE, UI_AUTO_LC_BUS_B_PURE));
  return 0;
}
