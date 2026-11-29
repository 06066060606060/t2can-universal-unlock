#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_v36c1_ulc_confirm_capture_pure.cpp"
#include <cassert>
#include <cstdint>
#include "can_research_capture_pure.h"

int main() {
  const uint16_t targets[] = {0x247, 0x3F8, 0x3E9, 0x24A, 0x3FD, 0x293};
  for (uint16_t id : targets) {
    assert(researchUlcConfirmTargetIdPure(id));
  }
  const uint16_t rejects[] = {0x000, 0x118, 0x239, 0x370, 0x389, 0x399, 0x5D9, 0x7FF};
  for (uint16_t id : rejects) {
    assert(!researchUlcConfirmTargetIdPure(id));
  }
  return 0;
}
