#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_legacy_y_body_scroll_route.cpp"
#include <cassert>
#include "../vehicle_profile.h"

int main() {
  const uint8_t standardProfiles[] = {
      VEHICLE_MODEL_Y_JUNIPER, VEHICLE_MODEL_Y_LEGACY,
      VEHICLE_MODEL_3_HIGHLAND, VEHICLE_MODEL_3_LEGACY};
  for (const uint8_t id : standardProfiles) {
    assert(vehicleProfileTsl9InputOnBodyCanA(
        id, VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS));
    assert(!vehicleProfileTsl9InputOnBodyCanA(
        id, VEHICLE_TOPOLOGY_STANDARD_PARTY_CHASSIS));
  }
  assert(!vehicleProfileTsl9InputOnBodyCanA(
      VEHICLE_MODEL_YL, VEHICLE_TOPOLOGY_YL_PARTY_VH));
}
