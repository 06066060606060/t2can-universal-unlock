#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_v313_mode_h_single_pure.cpp"
#include <cassert>
#include <cstring>
#include "../nag_mode_h_variant_pure.h"
int main() {
 assert(nagModeHDefaultVariantPure()==1u);
 for(unsigned v=0;v<256;v++) assert(nagModeHVariantValidPure(v)==(v==1));
 assert(strcmp(nagModeHVariantLabelPure(1),"Mode H")==0);
}
