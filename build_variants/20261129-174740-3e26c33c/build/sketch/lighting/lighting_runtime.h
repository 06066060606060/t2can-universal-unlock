#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\lighting\\lighting_runtime.h"
#pragma once
#include "lighting_reference_pure.h"
#include "../auto_blinker_pure.h"
#include "../tesla_can_fields_pure.h"

// Logical roles are normalized at RX; physical BODY follows the active wiring.
// S/X uses other stalk/body layouts and must not receive these Model 3/Y frames.
static uint8_t lightingBodyBus(){
  if(activeProfileIsModelS2017())return 0u;
  if(activeCanAIsBody())return 1u;
  return activeVehicleProfile==VEHICLE_MODEL_YL?2u:0u;
}
struct LightingFrame { uint32_t can_id=0; uint8_t can_dlc=0,data[8]={}; };
enum : uint8_t { LIGHTING_BODY=0, LIGHTING_CHASSIS=1 };
// Caller holds canTxBarrierMutex. Never re-enter a public TX wrapper here.
static esp_err_t lightingTransmitLocked(const LightingFrame *frame){
  const uint8_t bus=lightingBodyBus();
  if(!frame||!bus||canTxAdministrativeHold||canUsbPassive()||!mcpReady||!twaiReady||
     !canTxBarrierAllowsMaskedPure(canTxBarrierState,canTxBarrierState.epoch,CAN_TX_FRESH_BOTH))return ESP_ERR_INVALID_STATE;
  if(bus==1u){
    struct can_frame out={};out.can_id=frame->can_id;out.can_dlc=frame->can_dlc;memcpy(out.data,frame->data,frame->can_dlc);
    const MCP2515::ERROR err=parkTxMcpSend(&out);
    const bool ok=err==MCP2515::ERROR_OK;
    canATraceRecordTx(&out,ok?MCP_TX_OK:MCP_TX_SEND_ERROR,err,CAN_TX_TRACE_SOURCE_DEFAULT);
    if(ok){++mcpTxOk;mcpTxFailConsecutive=0;}else{++mcpTxFail;if(mcpTxFailConsecutive<255u)++mcpTxFailConsecutive;}
    return ok?ESP_OK:ESP_FAIL;
  }
  if(!twaiNonSummonAdmissionOpen())return ESP_ERR_INVALID_STATE;
  twai_message_t out={};out.identifier=frame->can_id;out.data_length_code=frame->can_dlc;memcpy(out.data,frame->data,frame->can_dlc);
  const esp_err_t err=parkTxTwaiTransmit(&out,0);
  canBTraceRecordTx(&out,err,CAN_TX_TRACE_SOURCE_DEFAULT);return err;
}

struct LightingTemplate {
  bool valid=false, sent=false;
  uint32_t ms=0, sentMs=0;
  uint8_t data[8]={}, last[8]={}, counter=0;
};
#include "lighting_strobe.h"
struct LightingRuntime {
  LightingStrobeRuntime strobe;
  uint32_t epoch=0;
  LightingTemplate stalk, body;
  LightingAp1RunPure run={};
  LightingAp1PushPure train={};
  LightingDynHighPure dynamic={};
  LightingBrakeSignalPure brake[2]={};
  bool brakeSeen[2]={}; uint32_t brakeMs[2]={};
  uint8_t prevPush=0, beam5=0, beamD4=0, beam6=3;
  uint32_t carPushMs=0, beam5Ms=0, beam6Ms=0;
  bool dynSent=false;
  uint32_t lastBodyAttempt=0, lastStalkAttempt=0;
};
static portMUX_TYPE lightingSettingsMux=portMUX_INITIALIZER_UNLOCKED;
static LightingRuntime lightingState;
static bool lightingPermission=false;
static uint8_t lightingBrakeMode=0;
static uint32_t lightingTxOk=0,lightingTxFail=0;
static TaskHandle_t lightingWorkerHandle=nullptr;
static bool lightingWorkerStarting=false;
static bool lightingCleanupArmed=false;
static uint32_t lightingCleanupMs=0;
static constexpr uint32_t LIGHTING_OFF_CLEANUP_MS=1000u;
// Called with lightingSettingsMux held. Permissions, not AP state, own the worker.
static bool lightingEnabledLocked(){return lightingPermission||lightingBrakeMode!=0u||lightingHighStrobePermission||lightingRearFogPermission;}
static bool lightingCleanupPendingLocked(){return lightingState.dynSent||lightingState.strobe.release||lightingState.strobe.fogRelease;}
static bool lightingWorkerHasWork(){
  const uint32_t now=(uint32_t)millis();
  portENTER_CRITICAL(&lightingSettingsMux);
  bool work=lightingEnabledLocked();
  if(!work){
    const bool pending=lightingCleanupPendingLocked();
    if(!pending)lightingCleanupArmed=false;
    else if(!lightingCleanupArmed||uint32_t(now-lightingCleanupMs)>=LIGHTING_OFF_CLEANUP_MS){
      // Do not keep polling a silent/busy bus forever after the last OFF.
      lightingState.run={};lightingState.train={};lightingState.dynamic={};lightingState.dynSent=false;
      lightingState.strobe=LightingStrobeRuntime{};lightingCleanupArmed=false;
    }else work=true;
  }
  portEXIT_CRITICAL(&lightingSettingsMux);return work;
}
static void lightingTask(void *);

// Keep the worker alive until the caller commits or abandons the settings.
static bool lightingReserveWorker() {
  portENTER_CRITICAL(&lightingSettingsMux);
  lightingWorkerStarting = true;
  const bool alreadyRunning = lightingWorkerHandle != nullptr;
  portEXIT_CRITICAL(&lightingSettingsMux);
  if (alreadyRunning) return true;

  TaskHandle_t handle = nullptr;
  const bool created = xTaskCreatePinnedToCore(lightingTask, "lighting", 4096,
                                              nullptr, 1, &handle, 0) == pdPASS;
  portENTER_CRITICAL(&lightingSettingsMux);
  lightingWorkerHandle = handle;
  if (!created) lightingWorkerStarting = false;
  portEXIT_CRITICAL(&lightingSettingsMux);
  return created;
}

static bool lightingStartSavedSettings() {
  if (!lightingBodyBus() || !lightingWorkerHasWork()) return true;
  if (!lightingReserveWorker()) return false;
  portENTER_CRITICAL(&lightingSettingsMux);
  lightingWorkerStarting = false;
  portEXIT_CRITICAL(&lightingSettingsMux);
  return true;
}

static bool lightingApSnapshot(uint32_t now) {
  portENTER_CRITICAL(&stateMux);
  const bool ap=gateAPActive, valid=dasAutopilotStateValid;
  const uint8_t state=dasAutopilotState4;
  const uint32_t ms=lastDASStatusMillis;
  portEXIT_CRITICAL(&stateMux);
  // No reference harness exception: missing DAS data always closes the gate.
  return valid && ms!=0u && lightingApGateActivePure(ap,valid,state,ms,now);
}
static void lightingSettingsLoad(){
  Preferences p;uint32_t raw=0;
  if(p.begin("features",true)){raw=p.getUInt("lighting",0);p.end();}
  portENTER_CRITICAL(&lightingSettingsMux);
  if((raw&~0x11fu)==0u&&(raw&0x100u)&&((raw>>1)&3u)<=2u){lightingPermission=(raw&1u)!=0;lightingBrakeMode=(raw>>1)&3u;lightingHighStrobePermission=(raw&8u)!=0;lightingRearFogPermission=(raw&16u)!=0;}
  portEXIT_CRITICAL(&lightingSettingsMux);
}
static bool lightingSettingsSave(bool permission,uint8_t brakeMode,bool highStrobe=false,bool rearFog=false){
  if(brakeMode>2u||!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,pdMS_TO_TICKS(100))!=pdTRUE)return false;
  const bool enable = permission || brakeMode != 0u || highStrobe || rearFog;
  if (enable && !lightingReserveWorker()) {
    xSemaphoreGive(canTxBarrierMutex);
    return false;
  }

  Preferences p;bool saved=false;
  if(p.begin("features",false)){const uint32_t value=0x100u|(permission?1u:0u)|(uint32_t(brakeMode)<<1)|(highStrobe?8u:0u)|(rearFog?16u:0u);saved=p.putUInt("lighting",value)==sizeof(uint32_t)&&p.getUInt("lighting",0)==value;p.end();}
  portENTER_CRITICAL(&lightingSettingsMux);
  if(saved){if(permission!=lightingPermission||!permission){lightingState.run={};lightingState.train={};}if(brakeMode!=lightingBrakeMode)lightingDynHighResetPure(lightingState.dynamic);lightingStrobeConfigure(lightingState.strobe,highStrobe,rearFog);lightingHighStrobePermission=highStrobe;lightingRearFogPermission=rearFog;lightingPermission=permission;lightingBrakeMode=brakeMode;
    lightingCleanupArmed=!lightingEnabledLocked()&&lightingCleanupPendingLocked();lightingCleanupMs=(uint32_t)millis();
  }
  lightingWorkerStarting = false;
  portEXIT_CRITICAL(&lightingSettingsMux);
  xSemaphoreGive(canTxBarrierMutex);
  return saved;
}
static void lightingObserve(uint8_t bus,uint32_t id,uint8_t dlc,const uint8_t *data,uint32_t epoch,uint32_t ms){
  if(!lightingBodyBus()||!data||dlc>8u||id>0x7ffu||epoch==0u)return;
  const bool ap=lightingApSnapshot(ms);
  portENTER_CRITICAL(&lightingSettingsMux);
  if(lightingState.epoch!=epoch){lightingState=LightingRuntime{};lightingState.epoch=epoch;}
  auto &s=lightingState;
  if(bus==LIGHTING_CHASSIS&&((id==0x145u&&dlc==8u)||(id==0x39du&&dlc==5u))){
    const uint8_t i=id==0x145u?0u:1u;
    s.brake[i]=i==0?lightingDecodeBrake145Pure(data,dlc):lightingDecodeBrake39DPure(data,dlc);s.brakeMs[i]=ms;s.brakeSeen[i]=true;
  }
  if(bus==LIGHTING_BODY){
    lightingStrobeObserveFog(s.strobe,id,dlc,data,ms);
    if(id==0x3f5u&&dlc>=5u){s.beam5=lightingHighBeamControlStatePure(data);s.beamD4=data[4];s.beam5Ms=ms;}
    if(id==0x3f6u&&dlc>=1u){s.beam6=lightingHighBeamLeftStatusPure(data);s.beam6Ms=ms;}
    if((id==0x249u&&dlc==4u)||(id==0x3e9u&&dlc==8u)){
      auto &t=id==0x249u?s.stalk:s.body;
      const bool stalk=id==0x249u;
      const bool ownStrobe=stalk&&lightingStrobeEcho249(s.strobe,data,ms);
      const bool echo=ownStrobe||((!stalk||!lightingStrobeOwns249(s.strobe))&&t.sent&&uint32_t(ms-t.sentMs)<(stalk?700u:200u)&&
        (stalk?((data[1]&0xf0u)==(t.last[1]&0xf0u)&&memcmp(data+2,t.last+2,2)==0):memcmp(data,t.last,6)==0));
      const bool checksum=stalk?data[0]==leftStalkChecksumPure(data,data[1]&15u):data[7]==teslaAdditiveChecksumPure(0x3e9u,data);
      if(!echo&&checksum){
        t.valid=true;t.ms=ms;memcpy(t.data,data,dlc);
        if(!stalk||(s.train.left==0&&!lightingStrobeOwns249(s.strobe)))t.counter=stalk?(data[1]&15u):(data[6]>>4);
        if(stalk){
          lightingStrobeObserve249(s.strobe,data,ms,lightingHighStrobePermission&&activeTurnSignalVariant==TURN_SIGNAL_STALK);
          const uint8_t push=(data[1]>>4)&3u;
          const bool quiet=!t.sent||uint32_t(ms-t.sentMs)>=LIGHTING_AP1_TX_QUIET_MS;
          lightingAp1RunStepPure(s.run,lightingPermission&&ap&&activeTurnSignalVariant==TURN_SIGNAL_STALK,push==2u&&s.prevPush!=2u,quiet,ms);
          s.prevPush=push;if(push==2u)s.carPushMs=ms;
        }
      }
    }
  }
  portEXIT_CRITICAL(&lightingSettingsMux);
}
static void lightingService(){
  // All options OFF: do not contend for the shared CAN TX barrier.
  if(!lightingWorkerHasWork())return;
  const uint32_t now=millis();
  if(!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return;
  if(!lightingWorkerHasWork()){xSemaphoreGive(canTxBarrierMutex);return;}
  const uint32_t epoch=canTxBarrierState.epoch;
  const bool transport=!canTxAdministrativeHold&&!canUsbPassive()&&lightingBodyBus()!=0u&&mcpReady&&twaiReady&&canTxBarrierAllowsMaskedPure(canTxBarrierState,epoch,CAN_TX_FRESH_BOTH)&&(lightingBodyBus()!=2u||twaiNonSummonAdmissionOpen());
  const bool ap=lightingApSnapshot(now);
  portENTER_CRITICAL(&stateMux);
  const uint8_t gear=gear118Raw;const uint32_t gearMs=gear118Ms;
  portEXIT_CRITICAL(&stateMux);
  portENTER_CRITICAL(&nagCtxMux);
  const bool speedValid=nagCtx.vehicleSpeedValid&&uint32_t(now-nagCtx.lastVehicleSpeedMs)<=500u;
  const int32_t speed=nagPartySpeedKphX100Pure(nagCtx.vehicleSpeedRaw);
  portEXIT_CRITICAL(&nagCtxMux);
  portENTER_CRITICAL(&blinkAMux);
  const bool blinkerBusy=activeTurn!=STALK_IDLE||blinkerTxRequestState.pendingDir!=0u;
  portEXIT_CRITICAL(&blinkAMux);
  LightingFrame out={};bool send=false,stalkSend=false;uint8_t counter=0;bool requested=false;uint8_t strobeKind=0;
  portENTER_CRITICAL(&lightingSettingsMux);
  auto &s=lightingState;
  if(s.epoch!=epoch){s=LightingRuntime{};s.epoch=epoch;}
  if(!transport){s.run={};s.train={};s.dynamic={};s.dynSent=false;s.strobe=LightingStrobeRuntime{};}
  else {
    lightingAp1RunStepPure(s.run,lightingPermission&&ap&&activeTurnSignalVariant==TURN_SIGNAL_STALK,false,true,now);
    const bool beam=lightingPermission&&ap&&s.run.running&&!lightingStrobeOwns249(s.strobe);
    LightingBrakeSignalPure a={},b={};
    if(s.brakeSeen[0]&&uint32_t(now-s.brakeMs[0])<=300u)a=s.brake[0];
    if(s.brakeSeen[1]&&uint32_t(now-s.brakeMs[1])<=300u)b=s.brake[1];
    const auto brake=lightingMergeBrakePure(a,b);
    const bool driveFresh=gearMs!=0u&&uint32_t(now-gearMs)<=500u&&speedValid;
    lightingDynHighStepPure(s.dynamic,driveFresh?lightingBrakeMode:0u,brake.brake,brake.hard,gear,driveFresh?speed:0);
    requested=s.dynamic.requested;
    bool fresh=false,lit=false,cancel=false;
    lightingBeamReportPure(now,s.beam6Ms,s.beam6,s.beam5Ms,s.beam5,fresh,lit,cancel,s.beamD4,s.beam5Ms!=0u);
    LightingAp1TopupEventPure event={};
    bool train=false;
    if(!beam)lightingAp1PushResetPure(s.train);
    else if(fresh||s.train.left!=0u)train=lightingAp1TopupDuePure(s.train,beam,fresh,lit,s.carPushMs!=0u&&uint32_t(now-s.carPushMs)<120u,s.carPushMs,now,LIGHTING_TOPUP_PROFILE_RETRY,&event);
    // Own four-frame train yields to normal blinker work; never replace a real stalk action.
    strobeKind=lightingStrobePrepare(s.strobe,s.stalk,now,blinkerBusy,out);
    if(strobeKind){send=true;}
    else if(train&&!lightingStrobeOwns249(s.strobe)&&!blinkerBusy&&s.stalk.valid&&uint32_t(now-s.stalk.ms)<=200u&&uint32_t(now-s.lastStalkAttempt)>=10u&&((s.stalk.data[1]>>4)&3u)==0u&&(s.stalk.data[2]&15u)==0u){
      stalkSend=send=true;out.can_id=0x249u;out.can_dlc=4;memcpy(out.data,s.stalk.data,4);
      counter=(s.stalk.counter+1u)&15u;out.data[1]=(out.data[1]&0xc0u)|0x20u|counter;
      out.data[0]=leftStalkChecksumPure(out.data,counter);s.lastStalkAttempt=now;
    }else if(s.body.valid&&uint32_t(now-s.body.ms)<=1500u&&uint32_t(now-s.lastBodyAttempt)>=20u&&(beam||requested||s.dynSent)){
      send=true;out.can_id=0x3e9u;out.can_dlc=8;memcpy(out.data,s.body.data,8);
      // Preserve the car's brake request and all unrelated bits. No beam write on stop.
      if(requested)lightingApplyDynamicBrakePure(out.data,true);
      if(beam)lightingApplyApForcedHighBeamPure(out.data,true,true);
      counter=(s.body.counter+1u)&15u;out.data[6]=(out.data[6]&15u)|(counter<<4);
      out.data[7]=teslaAdditiveChecksumPure(0x3e9u,out.data);s.lastBodyAttempt=now;
    }
  }
  portEXIT_CRITICAL(&lightingSettingsMux);
  if(send){
    const esp_err_t result=lightingTransmitLocked(&out);
    portENTER_CRITICAL(&lightingSettingsMux);
    if(result==ESP_OK){
      lightingTxOk++;if(strobeKind){lightingStrobeSent(s.strobe,s.stalk,strobeKind,out,now);}else{auto &t=stalkSend?s.stalk:s.body;t.counter=counter;t.sent=true;t.sentMs=now;memcpy(t.last,out.data,out.can_dlc);
      if(stalkSend)lightingAp1PushSentPure(s.train);else s.dynSent=requested;}
    }else {lightingTxFail++;if(strobeKind)lightingStrobeFailed(lightingState.strobe,strobeKind,now);}
    portEXIT_CRITICAL(&lightingSettingsMux);
  }
  xSemaphoreGive(canTxBarrierMutex);
}
static void lightingTask(void *) {
  for (;;) {
    if (lightingWorkerHasWork()) {
      lightingService();
    } else {
      portENTER_CRITICAL(&lightingSettingsMux);
      // Recheck under the same lock as settings publication and task creation.
      const bool finished = !lightingWorkerStarting && !lightingEnabledLocked() &&
                            !lightingCleanupArmed;
      if (finished) lightingWorkerHandle = nullptr;
      portEXIT_CRITICAL(&lightingSettingsMux);
      if (finished) {
        vTaskDelete(nullptr);
        return;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// Physical bus 0 = MCP CAN A, 1 = TWAI CAN B. BODY and CHASSIS swap on YL.
static void lightingObservePhysical(uint8_t physical,uint32_t id,uint8_t dlc,const uint8_t *data,uint32_t epoch,uint32_t ms){
  const uint8_t body=lightingBodyBus();if(!body)return;
  const uint8_t role=physical==body-1u?LIGHTING_BODY:LIGHTING_CHASSIS;
  lightingObserve(role,id,dlc,data,epoch,ms);
}
