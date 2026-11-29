#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\host_generated_header\\test_index_html_compile.cpp"
#include "index_html.h"

static_assert(INDEX_HTML_GZ_LEN > 0, "embedded dashboard must not be empty");
static_assert(sizeof(INDEX_HTML_GZ) == INDEX_HTML_GZ_LEN,
              "generated length must match the byte array");

int main() {
  return INDEX_HTML_GZ[0] == 0x1f && INDEX_HTML_GZ[1] == 0x8b ? 0 : 1;
}
