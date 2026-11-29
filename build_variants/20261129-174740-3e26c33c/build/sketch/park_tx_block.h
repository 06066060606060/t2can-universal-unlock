#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\park_tx_block.h"
#pragma once
#include "park_tx_block_pure.h"
// Publish from decoded gear/Summon state; never infer P from missing traffic.
static portMUX_TYPE parkTxMux=portMUX_INITIALIZER_UNLOCKED;
static bool parkTxEnabled=false,parkTxConfirmedPark=false,parkTxSummoning=false;
static uint32_t parkTxPurgeGeneration=0u;
static volatile bool parkTxBlockedFast=false,parkTxPurgePending=false;
static void parkTxPublishLocked(){
  const bool blocked=parkTxBlockedPure(parkTxEnabled,parkTxConfirmedPark,parkTxSummoning);
  if(blocked&&!__atomic_load_n(&parkTxBlockedFast,__ATOMIC_ACQUIRE)){
    ++parkTxPurgeGeneration;__atomic_store_n(&parkTxPurgePending,true,__ATOMIC_RELEASE);
  }
  __atomic_store_n(&parkTxBlockedFast,blocked,__ATOMIC_RELEASE);
}
static void parkTxObserve(bool confirmedPark,bool summoning){
  portENTER_CRITICAL(&parkTxMux);parkTxConfirmedPark=confirmedPark;parkTxSummoning=summoning;parkTxPublishLocked();portEXIT_CRITICAL(&parkTxMux);
}
static bool parkTxIsBlocked(){return __atomic_load_n(&parkTxBlockedFast,__ATOMIC_ACQUIRE);}
static bool parkTxIsEnabled(){portENTER_CRITICAL(&parkTxMux);const bool enabled=parkTxEnabled;portEXIT_CRITICAL(&parkTxMux);return enabled;}
static void parkTxSetEnabled(bool enabled){
  portENTER_CRITICAL(&parkTxMux);parkTxEnabled=enabled;parkTxPublishLocked();portEXIT_CRITICAL(&parkTxMux);
}
static void parkTxLoad(){Preferences p;bool enabled=false;if(p.begin("r79",true)){enabled=p.getBool("blockPark",false);p.end();}parkTxSetEnabled(enabled);}
// Called outside state/SPI critical sections. Failed purge keeps all TX closed.
static void parkTxService(){
  if(canTxAdministrativeHold||!__atomic_load_n(&parkTxPurgePending,__ATOMIC_ACQUIRE)||!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return;
  portENTER_CRITICAL(&parkTxMux);const uint32_t generation=parkTxPurgeGeneration;portEXIT_CRITICAL(&parkTxMux);
  bool ok=!twaiReady||twai_clear_transmit_queue()==ESP_OK;
  portENTER_CRITICAL(&parkTxMux);
  if(ok&&generation==parkTxPurgeGeneration)__atomic_store_n(&parkTxPurgePending,false,__ATOMIC_RELEASE);
  portEXIT_CRITICAL(&parkTxMux);xSemaphoreGive(canTxBarrierMutex);
}
static bool parkTxSave(bool enabled){
  if(!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,pdMS_TO_TICKS(100))!=pdTRUE)return false;
  Preferences p;bool saved=false;
  if(p.begin("r79",false)){saved=p.putBool("blockPark",enabled)==sizeof(bool)&&p.getBool("blockPark",!enabled)==enabled;p.end();}
  if(saved)parkTxSetEnabled(enabled);
  xSemaphoreGive(canTxBarrierMutex);if(saved)parkTxService();return saved;
}
static bool parkTxAllowed(uint8_t bus,uint32_t id,uint8_t dlc,bool ext,bool rtr,const uint8_t *data,bool restoreSource){
  if(__atomic_load_n(&parkTxPurgePending,__ATOMIC_ACQUIRE))return false;
  if(!parkTxIsBlocked())return true;
  const uint8_t restoreBus=activeProfileTlsscRestoreSupported()?(activeProfileUsesYlTopology()?1u:2u):0u;
  return parkTxRestoreFramePure(restoreSource,bus,restoreBus,id,dlc,ext,rtr,data);
}
// Single final admission boundary for ordinary and direct feature sends.
static esp_err_t parkTxTwaiTransmit(const twai_message_t *msg,TickType_t wait,bool restoreSource=false){
  if(!msg)return ESP_ERR_INVALID_ARG;
  if(!parkTxAllowed(2u,msg->identifier,msg->data_length_code,msg->extd,msg->rtr,msg->data,restoreSource))return ESP_ERR_INVALID_STATE;
  return twai_transmit(msg,wait);
}
static MCP2515::ERROR parkTxMcpSend(const struct can_frame *msg,bool restoreSource=false){
  if(!msg||(msg->can_id&CAN_ERR_FLAG)!=0u)return MCP2515::ERROR_FAIL;
  if(!parkTxAllowed(1u,msg->can_id&CAN_EFF_MASK,msg->can_dlc,(msg->can_id&CAN_EFF_FLAG)!=0u,(msg->can_id&CAN_RTR_FLAG)!=0u,msg->data,restoreSource))return MCP2515::ERROR_FAIL;
  return Can_A.sendMessage(msg);
}
