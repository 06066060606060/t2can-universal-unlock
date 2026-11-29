#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\fsd_settings.h"
#pragma once
static bool dcasComposeLocked(uint8_t bus,uint32_t id,uint8_t dlc,uint8_t *data,uint32_t epoch,uint32_t ms);
static void dcasRecordTransmit(uint8_t mux,esp_err_t err);
// FSD master + CHASSIS MUX0 bit46; multiplexor is never rewritten.
static portMUX_TYPE fsdSettingsMux = portMUX_INITIALIZER_UNLOCKED;
static bool fsdSettingsEnabled = false;
static bool fsdSettingsDoorButton = false;
static uint8_t fsdSettingsValues = 0;
static bool fsdSettingsSeen[2] = {};
static uint8_t fsdSettingsStock[8] = {};
static uint32_t fsdSettingsMs[2] = {}, fsdSettingsEpoch[2] = {};
static uint32_t fsdSettingsTxOk = 0, fsdSettingsTxFail = 0;

static bool r79ApDasFreshLocked(uint32_t now);
static bool fsdSettingsSupported(){return vehicleProfileTopologyValid(activeVehicleProfile,activeVehicleTopology)&&!activeProfileIsModelS2017()&&activeCanBIsChassis();}
static uint8_t fsdDriverProfileBus(){return !vehicleProfileTopologyValid(activeVehicleProfile,activeVehicleTopology)?0u:activeProfileUsesYlTopology()?2u:activeCanAIsBody()?1u:0u;}
#include "fsd_driver_profile.h"
// Reuse the application settings namespace so existing reset operations clear it.
static void fsdSettingsLoad() {
  Preferences prefs;
  uint32_t saved=0;
  if(prefs.begin("features",true)){saved=prefs.getUInt("fsd",0);prefs.end();}
  if((saved&~0x1FFFu)==0u && (saved&0x100u)) {
    fsdSettingsEnabled=(saved&0x40u)!=0u;
    fsdSettingsValues=saved&2u;
    fsdSettingsDoorButton=(saved&0x80u)!=0u;
  }
}
static bool fsdSettingsSave(bool enabled,uint8_t values,bool doorButton=false) {
  Preferences prefs;
  if(!prefs.begin("features",false)) return false;
  const bool ok=prefs.putUInt("fsd",0x100u|(enabled?0x40u:0u)|(doorButton?0x80u:0u)|(values&2u))==sizeof(uint32_t);
  prefs.end();return ok;
}
// Explicit S3XY action toggles only the persistent master under the final barrier.
static bool toggleFsdSettingsFromButton(){
  if(!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,pdMS_TO_TICKS(100))!=pdTRUE)return false;
  portENTER_CRITICAL(&fsdSettingsMux);
  const bool enabled=!fsdSettingsEnabled,suspend=fsdSettingsDoorButton;
  const uint8_t values=fsdSettingsValues;
  portEXIT_CRITICAL(&fsdSettingsMux);
  const bool saved=(!enabled||fsdSettingsSupported())&&fsdSettingsSave(enabled,values,suspend);
  if(saved){portENTER_CRITICAL(&fsdSettingsMux);fsdSettingsEnabled=enabled;portEXIT_CRITICAL(&fsdSettingsMux);}
  xSemaphoreGive(canTxBarrierMutex);return saved;
}
static void fsdSettingsObserve(uint8_t bus,uint32_t id,uint8_t dlc,const uint8_t *data,uint32_t epoch,uint32_t ms){
  fsdDriverProfileObserve(bus,id,dlc,data,epoch,ms);
  if(bus!=2u||!fsdSettingsSupported()||id!=0x3FDu||dlc!=8u||!data)return;
  const uint8_t mux=data[0]&7u;if(mux!=0)return;
  portENTER_CRITICAL(&fsdSettingsMux);const uint8_t slot=mux==0?0:1;
  fsdSettingsSeen[slot]=(data[7]&0x80u)!=0;fsdSettingsMs[slot]=ms;fsdSettingsEpoch[slot]=epoch;
  fsdSettingsStock[1]=(data[5]>>6)&1u;
  portEXIT_CRITICAL(&fsdSettingsMux);
}
// Door actions require fresh AP OFF and fresh speed strictly above 5 km/h.
// This gate is checked both when receiving the button edge and before saving.
static bool fsdSettingsDoorBlocked() {
  const uint32_t now=(uint32_t)millis();
  portENTER_CRITICAL(&stateMux);
  const bool blocked=!r79ApDasFreshLocked(now) ||
      dasStateApActivePure(dasAutopilotStateValid,dasAutopilotState4);
  portEXIT_CRITICAL(&stateMux);
  portENTER_CRITICAL(&nagCtxMux);
  const bool moving=nagCtx.vehicleSpeedValid && nagCtx.lastVehicleSpeedMs!=0u &&
      uint32_t(now-nagCtx.lastVehicleSpeedMs)<=NAG_SPEED_FRESH_MS &&
      nagPartySpeedKphX100Pure(nagCtx.vehicleSpeedRaw)>500;
  portEXIT_CRITICAL(&nagCtxMux);
  return blocked || !moving;
}
// Caller holds the final TX barrier. Only selected fields are patched.
static bool fsdSettingsPatch(uint8_t bus, uint8_t *data) {
  if(bus!=2u || !fsdSettingsSupported() || !(data[7]&0x80u)) return false;
  const uint8_t mux=data[0]&7u;
  if(mux!=0u) return false;
  portENTER_CRITICAL(&fsdSettingsMux);
  const bool enabled=fsdSettingsEnabled; const uint8_t values=fsdSettingsValues;
  portEXIT_CRITICAL(&fsdSettingsMux);
  if(!enabled) return false;
  data[5]=(data[5]&0xBFu)|((values&2u)?0x40u:0u);
  return true;
}
static void fsdSettingsRecord(esp_err_t err) {
  portENTER_CRITICAL(&fsdSettingsMux);
  if(err==ESP_OK) fsdSettingsTxOk++; else fsdSettingsTxFail++;
  portEXIT_CRITICAL(&fsdSettingsMux);
}
// Shared MUX0 clone: preserve the original when TLSSC cannot be admitted.
static bool fsdSettingsWantsEcho(const twai_message_t &stock){
  if(stock.extd||stock.rtr||stock.identifier!=0x3fdu||stock.data_length_code!=8u)return false;
  uint8_t data[8];memcpy(data,stock.data,8u);return fsdSettingsPatch(2u,data);
}
static esp_err_t fsdSettingsTransmit(const twai_message_t &stock,const twai_message_t &proposed,
    bool tlssc,uint32_t epoch,uint32_t receivedMs){
  if(!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return ESP_ERR_INVALID_STATE;
  const bool transport=!canTxAdministrativeHold&&!canUsbPassive()&&mcpReady&&twaiReady&&epoch!=0u&&
      epoch==canTxBarrierState.epoch&&uint32_t((uint32_t)millis()-receivedMs)<=100u&&autopilotControlAdmissionOpen();
  const uint8_t mask=activeProfileIsModelS2017()?CAN_TX_FRESH_PARTY:CAN_TX_FRESH_BOTH;
  const bool tlsscAllowed=transport&&tlssc&&autopilotControlTransportReady()&&canTxBarrierAllowsMaskedPure(canTxBarrierState,epoch,mask);
  twai_message_t out=tlsscAllowed?proposed:stock;
  const bool fsd=transport&&fsdSettingsWantsEcho(stock)&&fsdSettingsPatch(2u,out.data);
  const bool dcas=transport&&!stock.extd&&!stock.rtr&&dcasComposeLocked(2u,stock.identifier,stock.data_length_code,out.data,epoch,receivedMs);
  esp_err_t err=ESP_ERR_INVALID_STATE;
  if(tlsscAllowed||fsd||dcas){err=autopilotControlTransmitLocked(&out,0);if(!activeProfileIsModelS2017())canBTraceRecordTx(&out,err);if(fsd)fsdSettingsRecord(err);if(dcas)dcasRecordTransmit(0u,err);}
  xSemaphoreGive(canTxBarrierMutex);
  return tlssc&&!tlsscAllowed?ESP_ERR_INVALID_STATE:err;
}

// A CAN RX edge queues a bounded request. NVS writes run in the web task only.
static uint8_t fsdDoorPending=0;
static uint32_t fsdDoorRequestMs=0,fsdDoorEpoch=0;
static uint32_t fsdDoorToggleCount=0,fsdDoorSaveFailures=0;
static void fsdSettingsDoorRequest(){
  const uint32_t now=millis(),epoch=canTxBarrierState.epoch;
  if(!fsdSettingsSupported()||epoch==0u||canUsbPassive()||canTxAdministrativeHold||fsdSettingsDoorBlocked())return;
  portENTER_CRITICAL(&fsdSettingsMux);
  if(epoch!=fsdDoorEpoch||uint32_t(now-fsdDoorRequestMs)>500u)fsdDoorPending=0;
  if(fsdSettingsDoorButton&&fsdDoorPending<4u){fsdDoorPending++;fsdDoorRequestMs=now;fsdDoorEpoch=epoch;}
  portEXIT_CRITICAL(&fsdSettingsMux);
}
static void fsdSettingsDoorService(){
  portENTER_CRITICAL(&fsdSettingsMux);const bool pending=fsdDoorPending!=0u;portEXIT_CRITICAL(&fsdSettingsMux);
  if(!pending||!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return;
  const uint32_t now=millis();
  const bool manual=fsdSettingsSupported()&&!canUsbPassive()&&!canTxAdministrativeHold&&!fsdSettingsDoorBlocked();
  portENTER_CRITICAL(&fsdSettingsMux);
  const bool allowed=fsdDoorPending!=0u&&fsdSettingsDoorButton&&manual&&fsdDoorEpoch!=0u&&fsdDoorEpoch==canTxBarrierState.epoch&&uint32_t(now-fsdDoorRequestMs)<=500u;
  const bool enabled=!fsdSettingsEnabled,door=fsdSettingsDoorButton;const uint8_t values=fsdSettingsValues;
  if(allowed)fsdDoorPending--;else fsdDoorPending=0;
  portEXIT_CRITICAL(&fsdSettingsMux);
  if(allowed){
    const bool saved=fsdSettingsSave(enabled,values,door);
    portENTER_CRITICAL(&fsdSettingsMux);
    if(saved){fsdSettingsEnabled=enabled;fsdDoorToggleCount++;}else fsdDoorSaveFailures++;
    portEXIT_CRITICAL(&fsdSettingsMux);
  }
  xSemaphoreGive(canTxBarrierMutex);
}
