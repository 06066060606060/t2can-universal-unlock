#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\eap_anti_restart.h"
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

// Adapted from commit 5b841783: startup-only cached 0x331 replay.
// Local routing, DLC validation, final TX barrier and Restore exception remain authoritative.
static constexpr uint32_t EAP_NR_WINDOW_MS=60000u,EAP_NR_PERIOD_MS=100u,EAP_NR_STOCK_FRESH_MS=2000u;
static constexpr uint16_t EAP_NR_MAX_FRAME=600u;
struct EapNrRecord {uint8_t version,profile,bus,dlc,data[8];};
static_assert(sizeof(EapNrRecord)==12u,"EAP cache record layout");
struct EapNrState {
  EapNrRecord frame={};
  bool valid=false,stockSeen=false,persisted=false,persistAttempted=false;
  bool armed=false,expired=false,attempted=false;
  uint32_t stockMs=0,stockEpoch=0,armedMs=0,lastAttemptMs=0,lastPersistMs=0;
  uint32_t replayOk=0,replayFail=0,replayBusy=0,replaySkip=0;
  uint16_t burst=0;
  int32_t lastErr=ESP_OK;
};
static EapNrState eapNrState;
static bool eapNrRecordValid(const EapNrRecord &f){
  return f.version==1u&&activeProfileTlsscRestoreSupported()&&vehicleProfileTopologyValid(activeVehicleProfile,activeVehicleTopology)&&f.profile==activeVehicleProfile&&
      f.bus==tlsscRestoreBus()&&(f.dlc==6u||f.dlc==8u)&&(f.data[0]&0x3fu)==0x1bu;
}
static void eapNrLoad(){
  EapNrRecord f={};Preferences p;bool valid=false;
  // A single atomic blob binds payload, DLC, profile and physical role together.
  // Untagged strings from older implementations cannot leak into another profile.
  if(p.begin("features",true)){
    valid=p.getBytesLength("eapFrame")==sizeof(f)&&p.getBytes("eapFrame",&f,sizeof(f))==sizeof(f)&&eapNrRecordValid(f);
    p.end();
  }
  portENTER_CRITICAL(&tlsscRestoreMux);eapNrState={};
  if(valid){eapNrState.frame=f;eapNrState.valid=true;}
  portEXIT_CRITICAL(&tlsscRestoreMux);
}
// RX only: copy a genuine current stock frame. Never access flash from a CAN task.
static void eapNrObserve331(uint8_t bus,uint32_t id,uint8_t dlc,const uint8_t *data,uint32_t epoch,uint32_t ms){
  if(bus!=tlsscRestoreBus()||id!=0x331u||(dlc!=6u&&dlc!=8u)||!data||epoch==0u||
     epoch!=canTxBarrierState.epoch||uint32_t((uint32_t)millis()-ms)>100u||(!activeProfileTlsscRestoreSupported()||!vehicleProfileTopologyValid(activeVehicleProfile,activeVehicleTopology)))return;
  EapNrRecord f={};f.version=1;f.profile=activeVehicleProfile;f.bus=bus;f.dlc=dlc;
  memcpy(f.data,data,dlc);f.data[0]=(f.data[0]&0xc0u)|0x1bu;
  portENTER_CRITICAL(&tlsscRestoreMux);
  eapNrState.frame=f;eapNrState.valid=true;eapNrState.stockSeen=true;eapNrState.stockMs=ms;eapNrState.stockEpoch=epoch;
  portEXIT_CRITICAL(&tlsscRestoreMux);
}
// Web task only: at most one successful cache write per boot, after real RX.
static void eapNrPersistFrame(){
  const uint32_t now=(uint32_t)millis();EapNrRecord f={};bool save=false;
  portENTER_CRITICAL(&tlsscRestoreMux);auto &s=eapNrState;
  if(tlsscRestoreEnabled&&s.valid&&s.stockSeen&&!s.persisted&&eapNrRecordValid(s.frame)&&
     (!s.persistAttempted||uint32_t(now-s.lastPersistMs)>=1000u)){
    f=s.frame;s.persistAttempted=true;s.lastPersistMs=now;save=true;
  }
  portEXIT_CRITICAL(&tlsscRestoreMux);
  if(!save||canTxAdministrativeHold||canUsbPassive())return;
  Preferences p;bool saved=false;
  if(p.begin("features",false)){
    EapNrRecord verify={};
    saved=p.putBytes("eapFrame",&f,sizeof(f))==sizeof(f)&&p.getBytes("eapFrame",&verify,sizeof(verify))==sizeof(verify)&&memcmp(&verify,&f,sizeof(f))==0;
    p.end();
  }
  if(saved){portENTER_CRITICAL(&tlsscRestoreMux);eapNrState.persisted=true;portEXIT_CRITICAL(&tlsscRestoreMux);}
}
// One CAN-B service owner; CAN A uses MCP2515 and CAN B uses native TWAI.
// Startup replay deliberately permits silent buses, retaining ready/admin/passive/epoch gates.
static void eapNrTick(){
  const uint32_t now=(uint32_t)millis();
  portENTER_CRITICAL(&tlsscRestoreMux);auto &s=eapNrState;
  const bool due=tlsscRestoreEnabled&&!s.expired&&s.burst<EAP_NR_MAX_FRAME&&
      (!s.attempted||uint32_t(now-s.lastAttemptMs)>=EAP_NR_PERIOD_MS);
  if(due){s.attempted=true;s.lastAttemptMs=now;}
  portEXIT_CRITICAL(&tlsscRestoreMux);if(!due)return;
  if(!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE){
    portENTER_CRITICAL(&tlsscRestoreMux);++s.replayBusy;s.lastErr=ESP_ERR_TIMEOUT;portEXIT_CRITICAL(&tlsscRestoreMux);return;
  }
  // Already owned: canTxEpochSnapshot() would try to take this mutex a second time.
  const uint32_t epoch=canTxBarrierState.epoch;twai_message_t out={};uint8_t bus=0u;bool send=false;
  const bool transport=!canTxAdministrativeHold&&!canUsbPassive()&&(mcpReady&&twaiReady)&&epoch!=0u&&
      (tlsscRestoreBus()!=2u||twaiNonSummonAdmissionOpen());
  portENTER_CRITICAL(&tlsscRestoreMux);
  if(tlsscRestoreEnabled&&transport){
    if(!s.armed){s.armed=true;s.armedMs=now;}
    if(uint32_t(now-s.armedMs)>=EAP_NR_WINDOW_MS)s.expired=true;
    const bool fresh=s.stockSeen&&s.stockEpoch==epoch&&uint32_t(now-s.stockMs)<EAP_NR_STOCK_FRESH_MS;
    if(!s.expired&&s.burst<EAP_NR_MAX_FRAME&&s.valid&&eapNrRecordValid(s.frame)&&!fresh){
      bus=s.frame.bus;out.identifier=0x331u;out.data_length_code=s.frame.dlc;memcpy(out.data,s.frame.data,s.frame.dlc);send=true;
    }else ++s.replaySkip;
  }
  portEXIT_CRITICAL(&tlsscRestoreMux);
  if(send){
    const esp_err_t err=tlsscRestoreTransmitLocked(out,bus);
    portENTER_CRITICAL(&tlsscRestoreMux);s.lastErr=(int32_t)err;
    if(err==ESP_ERR_TIMEOUT)++s.replayBusy;
    else {++s.burst;if(err==ESP_OK)++s.replayOk;else ++s.replayFail;}
    portEXIT_CRITICAL(&tlsscRestoreMux);
  }
  xSemaphoreGive(canTxBarrierMutex);
}
static void eapNrStatsAppend(JsonWriterArduino &jw){
  portENTER_CRITICAL(&tlsscRestoreMux);const EapNrState s=eapNrState;portEXIT_CRITICAL(&tlsscRestoreMux);
  const bool valid=s.valid&&eapNrRecordValid(s.frame);char hex[17]={};
  if(valid)for(uint8_t i=0;i<s.frame.dlc;++i)snprintf(hex+2u*i,3,"%02X",s.frame.data[i]);
  const char *name=s.lastErr==ESP_OK?"OK":s.lastErr==ESP_ERR_TIMEOUT?"TX-busy":s.lastErr==ESP_ERR_INVALID_STATE?"gate-closed":"send-failed";
  jw.beginObject("eap");jw.boolean("cacheValid",valid);jw.u32("cacheLen",valid?s.frame.dlc:0u);jw.string("cacheHex",hex);
  jw.boolean("persisted",s.persisted);jw.u32("replayOk",s.replayOk);jw.u32("replayFail",s.replayFail);
  jw.u32("replayBusy",s.replayBusy);jw.u32("replaySkip",s.replaySkip);jw.u32("burst",s.burst);
  jw.i32("lastErr",s.lastErr);jw.string("lastErrName",name);jw.boolean("windowExpired",s.expired);
  jw.string("bus",tlsscRestoreBus()==1u?"CAN A":tlsscRestoreBus()==2u?"CAN B":"Unavailable");jw.endObject();
}
