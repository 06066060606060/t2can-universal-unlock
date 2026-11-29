#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\dcas_settings.h"
#pragma once
// Adapted from t2can-universal-unlock PR #33. No periodic replay.
static uint8_t dcasBusA(){return 1u;}
static uint8_t dcasBusB(){return 2u;}
static bool dcasSupported(){return !activeProfileIsModelS2017()&&vehicleProfileTopologyValid(activeVehicleProfile,activeVehicleTopology);}
static bool dcasBusAllowed(uint8_t bus){return dcasSupported()&&(bus==1u||(!activeProfileUsesYlTopology()&&bus==2u));}
static bool addwBusAllowed(uint8_t bus){return dcasSupported()&&(bus==dcasBusA()||bus==dcasBusB());}
static bool dcasPolicyBlocked(){return parkTxIsBlocked();}
static bool dcasBusReady(uint8_t bus){return bus==1u?mcpReady:bus==2u&&twaiReady;}
static esp_err_t dcasSendLocked(uint8_t bus,const uint8_t *data){
  if(bus==1u){struct can_frame f={};f.can_id=0x3fdu;f.can_dlc=8u;memcpy(f.data,data,8u);const auto err=parkTxMcpSend(&f);const bool ok=err==MCP2515::ERROR_OK;canATraceRecordTx(&f,ok?MCP_TX_OK:MCP_TX_SEND_ERROR,err,CAN_TX_TRACE_SOURCE_DEFAULT);if(ok){++mcpTxOk;mcpTxFailConsecutive=0;}else if(err!=MCP2515::ERROR_ALLTXBUSY){++mcpTxFail;if(mcpTxFailConsecutive<255u)++mcpTxFailConsecutive;}return ok?ESP_OK:err==MCP2515::ERROR_ALLTXBUSY?ESP_ERR_TIMEOUT:ESP_FAIL;}
  twai_message_t f={};f.identifier=0x3fdu;f.data_length_code=8u;memcpy(f.data,data,8u);const auto err=parkTxTwaiTransmit(&f,0);canBTraceRecordTx(&f,err);return err;
}
#pragma once
#include "max_offset_pure.h"

// PR #33 policy. Caller owns the common TX barrier for composition/transmission.
struct DcasConfig {bool clear=true,offsetEnabled=false;uint8_t percent=10u,profile=255u;bool addw=false;};
struct DcasStock {bool valid=false;uint8_t raw[8]={},profile=0,topology=0;uint32_t ms=0,epoch=0;};
static portMUX_TYPE dcasMux=portMUX_INITIALIZER_UNLOCKED;
static DcasConfig dcasConfig;
static DcasStock dcasStock[2][2];
static uint32_t dcasTxOk[2]={},dcasTxFail[2]={};
static DcasConfig dcasSnapshot(){portENTER_CRITICAL(&dcasMux);const auto c=dcasConfig;portEXIT_CRITICAL(&dcasMux);return c;}
static bool dcasConfigValid(const DcasConfig &c){return maxOffsetPercentAllowedPure(c.percent)&&(c.profile==255u||drivingProfileAllowedPure(c.profile));}
static void dcasLoad(){
  DcasConfig c;Preferences p;
  if(p.begin("labv3fd",true)){
    const uint32_t v=p.getUInt("dcasCfg",0u);
    if((v&0x80000000u)!=0u&&(v&~0x80ff3f07u)==0u){c.clear=v&1u;c.offsetEnabled=v&2u;c.percent=(v>>8)&63u;c.profile=(v>>16)&255u;c.addw=(v&4u)!=0u;}
    else{const uint16_t old=p.getUShort("maxoff",0xffffu);if(old!=0xffffu&&(old&uint16_t(~0x3f01u))==0u){c.offsetEnabled=old&1u;c.percent=uint8_t(old>>8);}c.clear=p.getUChar("dcas",1u)!=0u;c.profile=p.getUChar("profile",255u);}
    p.end();
  }
  if(!maxOffsetPercentAllowedPure(c.percent))c.percent=10u;
  if(c.profile!=255u&&!drivingProfileAllowedPure(c.profile))c.profile=255u;
  portENTER_CRITICAL(&dcasMux);dcasConfig=c;portEXIT_CRITICAL(&dcasMux);
}
static bool dcasSave(const DcasConfig &c){
  if(!dcasSupported()||!dcasConfigValid(c)||!canTxBarrierMutex)return false;
  const uint32_t packed=0x80000000u|(c.clear?1u:0u)|(c.offsetEnabled?2u:0u)|(c.addw?4u:0u)|(uint32_t(c.percent)<<8)|(uint32_t(c.profile)<<16);
  Preferences p;if(!p.begin("labv3fd",false))return false;
  const bool saved=p.putUInt("dcasCfg",packed)==sizeof(uint32_t);p.end();
  if(!saved||xSemaphoreTake(canTxBarrierMutex,portMAX_DELAY)!=pdTRUE)return false;
  portENTER_CRITICAL(&dcasMux);dcasConfig=c;portEXIT_CRITICAL(&dcasMux);
  xSemaphoreGive(canTxBarrierMutex);return true;
}
static bool dcasApActive(uint32_t now){
  portENTER_CRITICAL(&stateMux);const bool valid=dasAutopilotStateValid;const uint8_t ap=dasAutopilotState4;const uint32_t ms=lastDASStatusMillis;portEXIT_CRITICAL(&stateMux);
  return dcasClearActivePure(true,valid,ap,now,ms);
}
static bool dcasTransportLocked(uint8_t bus,uint32_t epoch,uint32_t ms,bool forAddw=false){
  const uint8_t mask=bus==dcasBusA()?CAN_TX_FRESH_PARTY:CAN_TX_FRESH_VH;
  return (forAddw?addwBusAllowed(bus):dcasBusAllowed(bus))&&!dcasPolicyBlocked()&&!canTxAdministrativeHold&&!canUsbPassive()&&dcasBusReady(bus)&&epoch!=0u&&
      epoch==canTxBarrierState.epoch&&uint32_t((uint32_t)millis()-ms)<=100u&&
      canTxBarrierAllowsMaskedPure(canTxBarrierState,epoch,mask)&&
      (bus!=dcasBusB()||twaiNonSummonAdmissionOpen());
}
static bool dcasComposeLocked(uint8_t bus,uint32_t id,uint8_t dlc,uint8_t *data,uint32_t epoch,uint32_t ms){
  if(id!=0x3fdu||dlc!=8u||!data||!dcasApActive((uint32_t)millis()))return false;
  const auto c=dcasSnapshot();const uint8_t mux=data[0]&7u;
  if(mux==0u){
    bool echo=false;
    if(c.clear&&dcasTransportLocked(bus,epoch,ms))echo=dcasBehaviorClearPure(data,dlc);
    if(c.addw&&dcasTransportLocked(bus,epoch,ms,true))echo=addwWarningsClearPure(data,dlc)||echo;
    return echo;
  }
  if(mux!=2u||!dcasTransportLocked(bus,epoch,ms))return false;
  if(c.clear)return c.profile!=255u&&drivingProfileReadPure(data)!=c.profile&&drivingProfileApplyPure(data,dlc,c.profile);
  if(!c.offsetEnabled||maxOffsetReadPure(data)==c.percent)return false;
  return maxOffsetApplyPure(data,dlc,true,c.percent);
}
static void dcasRecordTransmit(uint8_t mux,esp_err_t err){
  const uint8_t slot=mux==0u?0u:1u;portENTER_CRITICAL(&dcasMux);if(err==ESP_OK)++dcasTxOk[slot];else ++dcasTxFail[slot];portEXIT_CRITICAL(&dcasMux);
}
static void dcasObserve(uint8_t bus,uint32_t id,uint8_t dlc,bool extended,bool remote,const uint8_t *data,uint32_t epoch,uint32_t ms){
  if(!addwBusAllowed(bus)||id!=0x3fdu||dlc!=8u||extended||remote||!data||epoch==0u||epoch!=canTxBarrierState.epoch||uint32_t((uint32_t)millis()-ms)>100u)return;
  const uint8_t mux=data[0]&7u;if((mux!=0u&&mux!=2u)||(mux==2u&&!dcasBusAllowed(bus)))return;
  const uint8_t slot=bus==dcasBusA()?0u:1u;
  portENTER_CRITICAL(&dcasMux);auto &s=dcasStock[slot][mux==0u?0u:1u];s.valid=true;memcpy(s.raw,data,8u);s.ms=ms;s.epoch=epoch;s.profile=activeVehicleProfile;s.topology=activeVehicleTopology;portEXIT_CRITICAL(&dcasMux);
  // Native MUX0 shares the TLSSC/FSD clone; external MUX0 and all MUX2 follow stock.
  if(bus==dcasBusB()&&mux==0u)return;
  if(!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return;
  uint8_t out[8];memcpy(out,data,8u);
  if(dcasComposeLocked(bus,id,dlc,out,epoch,ms))dcasRecordTransmit(mux,dcasSendLocked(bus,out));
  xSemaphoreGive(canTxBarrierMutex);
}
static String dcasStatsJson(){
  const uint32_t now=(uint32_t)millis();const auto c=dcasSnapshot();DcasStock stock[2][2];uint32_t ok[2],fail[2];
  portENTER_CRITICAL(&dcasMux);memcpy(stock,dcasStock,sizeof(stock));memcpy(ok,dcasTxOk,sizeof(ok));memcpy(fail,dcasTxFail,sizeof(fail));portEXIT_CRITICAL(&dcasMux);
  String json;JsonWriterArduino jw(json);jw.boolean("supported",dcasSupported());jw.boolean("dcas",c.clear);jw.boolean("addw",c.addw);jw.boolean("enabled",c.offsetEnabled);jw.u32("percent",c.percent);jw.u32("profile",c.profile);jw.boolean("apActive",dcasApActive(now));jw.boolean("transportBlocked",canUsbPassive()||canTxAdministrativeHold||dcasPolicyBlocked());
  jw.u32("dcasTxOk",ok[0]);jw.u32("dcasTxFail",fail[0]);jw.u32("mux2TxOk",ok[1]);jw.u32("mux2TxFail",fail[1]);
  for(uint8_t i=0;i<2u;i++){
    const auto &s=stock[i][1];const auto &zero=stock[i][0];const bool zeroFresh=zero.valid&&zero.profile==activeVehicleProfile&&zero.topology==activeVehicleTopology&&zero.epoch==canTxBarrierState.epoch&&uint32_t(now-zero.ms)<=3000u;const bool fresh=s.valid&&s.profile==activeVehicleProfile&&s.topology==activeVehicleTopology&&s.epoch==canTxBarrierState.epoch&&uint32_t(now-s.ms)<=3000u;
    String key=i==0u?"a":"b";jw.boolean((key+"Allowed").c_str(),dcasBusAllowed(i==0u?dcasBusA():dcasBusB()));jw.boolean((key+"Fresh").c_str(),fresh);jw.i32((key+"Mux").c_str(),fresh?s.raw[0]&7u:-1);jw.i32((key+"Dcas").c_str(),zeroFresh?dcasBehaviorReadPure(zero.raw):-1);jw.boolean((key+"AddwAllowed").c_str(),addwBusAllowed(i==0u?dcasBusA():dcasBusB()));jw.i32((key+"Addw").c_str(),zeroFresh?addwWarningsReadPure(zero.raw):-1);jw.i32((key+"Offset").c_str(),fresh&&((s.raw[0]&7u)==2u)?maxOffsetReadPure(s.raw):-1);jw.i32((key+"Profile").c_str(),fresh&&((s.raw[0]&7u)==2u)?drivingProfileReadPure(s.raw):-1);
  }
  jw.finish();return json;
}
