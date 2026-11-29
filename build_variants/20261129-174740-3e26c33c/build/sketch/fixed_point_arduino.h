#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\fixed_point_arduino.h"
#pragma once
#include "fixed_point_pure.h"

static inline String fixedPointString(int32_t scaled, uint8_t decimals) {
  char buf[24] = {};
  if (!formatFixedPure(scaled, decimals, buf, sizeof(buf))) return String("0");
  return String(buf);
}

static inline String centiString(int32_t centi) {
  return fixedPointString(centi, 2u);
}
