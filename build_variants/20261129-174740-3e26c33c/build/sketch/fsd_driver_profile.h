#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\fsd_driver_profile.h"
#pragma once
// Read-only BODY 0x286 UI_driverProfileRecall2, byte4 bits0..3.
static bool fsdDriverProfileSeen=false;
static uint8_t fsdDriverProfileIndex=0;
static uint32_t fsdDriverProfileMs=0,fsdDriverProfileEpoch=0;
static void fsdDriverProfileObserve(uint8_t bus,uint32_t id,uint8_t dlc,const uint8_t *data,uint32_t epoch,uint32_t ms){
  if((fsdDriverProfileBus()==0u||bus!=fsdDriverProfileBus())||id!=0x286u||dlc!=5u||!data||epoch==0u||epoch!=canTxBarrierState.epoch||uint32_t((uint32_t)millis()-ms)>100u)return;
  portENTER_CRITICAL(&fsdSettingsMux);
  fsdDriverProfileSeen=true;fsdDriverProfileIndex=data[4]&15u;fsdDriverProfileMs=ms;fsdDriverProfileEpoch=epoch;
  portEXIT_CRITICAL(&fsdSettingsMux);
}
