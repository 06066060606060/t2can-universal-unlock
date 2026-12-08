#include "summon_range_research_pure.h"
#include <cassert>
#include <cstring>
#include <stdint.h>

int main() {
  assert(summonRangeResearchHeartbeatDue(true, true, true, 1000, true, 1, 3900, 4000));
  assert(!summonRangeResearchHeartbeatDue(true, true, true, 1000, true, 1, 3901, 4001));
  assert(!summonRangeResearchHeartbeatDue(true, true, true, 1000, true, 1, 3901, 4000));
  assert(!summonRangeResearchHeartbeatDue(false, true, true, 1000, true, 1, 3900, 4000));
  assert(!summonRangeResearchHeartbeatDue(true, false, true, 1000, true, 1, 3900, 4000));
  assert(!summonRangeResearchHeartbeatDue(true, true, true, 1000, true, 1, 5000, 5002));
  assert(summonRangeResearchHeartbeatDue(true, true, true, UINT32_MAX - 1000,
                                        true, UINT32_MAX - 1000, UINT32_MAX - 200, 10));
  SummonRangeResearchCoordinates state;
  uint8_t zero[8] = {}, one[8] = {}, output[8] = {};
  assert(!summonRangeResearchCandidate(state, 0x3db, 8, false, false, zero, 1, output));
  assert(!summonRangeResearchObserve(state, 0x309, 7, false, false, zero, 100));
  assert(!summonRangeResearchObserve(state, 0x309, 8, true, false, zero, 100));
  assert(!summonRangeResearchObserve(state, 0x309, 8, false, true, zero, 100));
  for (unsigned bit = 0; bit < 64; ++bit) {
    memset(one, 0, sizeof(one));
    one[bit / 8] = (uint8_t)(1u << (bit % 8));
    assert(summonRangeResearchObserve(state, 0x309, 8, false, false, one, 100));
    assert(summonRangeResearchCandidate(state, 0x3db, 8, false, false, zero, 5100, output));
    for (unsigned i = 0; i < 8; ++i)
      assert(output[i] == (bit < 57 && i == bit / 8 ? one[i] : 0));
    assert(summonRangeResearchObserve(state, 0x309, 8, false, false, zero, 100));
    assert(summonRangeResearchCandidate(state, 0x3db, 8, false, false, one, 101, output));
    for (unsigned i = 0; i < 8; ++i)
      assert(output[i] == (bit >= 57 && i == bit / 8 ? one[i] : 0));
  }
  assert(!summonRangeResearchCandidate(state, 0x3db, 8, false, false, one, 5101, output));
  assert(!summonRangeResearchCandidate(state, 0x3db, 7, false, false, one, 101, output));
  assert(!summonRangeResearchCandidate(state, 0x3db, 8, true, false, one, 101, output));
  assert(!summonRangeResearchCandidate(state, 0x3db, 8, false, true, one, 101, output));
  assert(summonRangeResearchObserve(state, 0x309, 8, false, false, one, UINT32_MAX - 1));
  memcpy(output, zero, 8);
  assert(summonRangeResearchCandidate(state, 0x3db, 8, false, false, output, 2, output));
}
