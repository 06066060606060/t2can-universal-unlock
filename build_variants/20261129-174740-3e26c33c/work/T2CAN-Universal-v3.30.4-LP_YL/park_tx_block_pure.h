#pragma once
#include <stdint.h>
static inline bool parkTxBlockedPure(bool enabled,bool confirmedPark,bool summoning){return enabled&&(confirmedPark||summoning);}
static inline bool parkTxRestoreFramePure(bool restoreSource,uint8_t bus,uint8_t restoreBus,uint32_t id,uint8_t dlc,bool ext,bool rtr,const uint8_t *data){
  return restoreSource&&restoreBus!=0u&&bus==restoreBus&&id==0x331u&&(dlc==6u||dlc==8u)&&!ext&&!rtr&&data&&(data[0]&0x3fu)==0x1bu;
}
