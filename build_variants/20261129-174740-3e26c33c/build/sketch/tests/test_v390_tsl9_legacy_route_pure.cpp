#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_v390_tsl9_legacy_route_pure.cpp"
#include <assert.h>
#include <stdint.h>

#include "../tsl9_hands_on_0x399_pure.h"
#include "../vehicle_profile.h"

int main() {
  static_assert(TSL9_LEGACY_ROUTE_DEFAULT_PURE ==
                    TSL9_LEGACY_ROUTE_BODY_39B_PURE,
                "Legacy route defaults to Body 0x39B");
  assert(tsl9LegacyRouteSanitizePure(99u) ==
         TSL9_LEGACY_ROUTE_BODY_39B_PURE);

  const uint8_t legacyProfiles[] = {
      VEHICLE_MODEL_Y_LEGACY, VEHICLE_MODEL_3_LEGACY};
  for (uint8_t profile : legacyProfiles) {
    assert(vehicleProfileLegacyTsl9RouteSelectable(
        profile, VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS));
    assert(vehicleProfileNagTsl9OnBody39B(
        profile, VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS,
        TSL9_LEGACY_ROUTE_BODY_39B_PURE));
    assert(!vehicleProfileNagTsl9OnBody39B(
        profile, VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS,
        TSL9_LEGACY_ROUTE_CHASSIS_399_PURE));
  }

  assert(!vehicleProfileLegacyTsl9RouteSelectable(
      VEHICLE_MODEL_Y_JUNIPER,
      VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS));
  assert(!vehicleProfileNagTsl9OnBody39B(
      VEHICLE_MODEL_Y_JUNIPER,
      VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS,
      TSL9_LEGACY_ROUTE_BODY_39B_PURE));
  assert(!vehicleProfileNagTsl9OnBody39B(
      VEHICLE_MODEL_YL, VEHICLE_TOPOLOGY_YL_PARTY_VH,
      TSL9_LEGACY_ROUTE_BODY_39B_PURE));
  return 0;
}
