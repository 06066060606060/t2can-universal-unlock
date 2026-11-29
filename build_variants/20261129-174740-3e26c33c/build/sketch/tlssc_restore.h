#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tlssc_restore.h"
#pragma once
static portMUX_TYPE tlsscRestoreMux=portMUX_INITIALIZER_UNLOCKED;
static uint32_t tlsscRestoreTxOk=0,tlsscRestoreTxFail=0;
static uint8_t tlsscRestoreBus(){
  if(!activeProfileTlsscRestoreSupported())return 0u;
  return activeProfileUsesYlTopology()?1u:2u;
}



// Caller holds the common TX barrier. AP/Park never participates in this transport check.
static bool tlsscRestoreTransportLocked(uint32_t epoch){
  return epoch!=0u&&!canTxAdministrativeHold&&!canUsbPassive()&&mcpReady&&twaiReady&&
      canTxBarrierAllowsMaskedPure(canTxBarrierState,epoch,CAN_TX_FRESH_BOTH);
}
static esp_err_t tlsscRestoreTransmitLocked(const twai_message_t &frame,uint8_t bus){
  esp_err_t result=ESP_FAIL;
  if(bus==1u){
    struct can_frame out={};out.can_id=frame.identifier;out.can_dlc=frame.data_length_code;memcpy(out.data,frame.data,frame.data_length_code);
    const MCP2515::ERROR err=parkTxMcpSend(&out,true);const bool ok=err==MCP2515::ERROR_OK;
    canATraceRecordTx(&out,ok?MCP_TX_OK:MCP_TX_SEND_ERROR,err,CAN_TX_TRACE_SOURCE_DEFAULT);
    if(ok){++mcpTxOk;mcpTxFailConsecutive=0;}else if(err!=MCP2515::ERROR_ALLTXBUSY){++mcpTxFail;if(mcpTxFailConsecutive<255u)++mcpTxFailConsecutive;}
    result=ok?ESP_OK:err==MCP2515::ERROR_ALLTXBUSY?ESP_ERR_TIMEOUT:ESP_FAIL;
  }else if(bus==2u){
    result=parkTxTwaiTransmit(&frame,0,true);canBTraceRecordTx(&frame,result,CAN_TX_TRACE_SOURCE_DEFAULT);
  }
  portENTER_CRITICAL(&tlsscRestoreMux);
  if(result==ESP_OK)++tlsscRestoreTxOk;else if(result!=ESP_ERR_TIMEOUT)++tlsscRestoreTxFail;
  portEXIT_CRITICAL(&tlsscRestoreMux);
  return result;
}
// Classic stock-follow echo; the startup cache/replay is serviced separately.
static void tlsscRestoreObserve(const twai_message_t &src,uint32_t epoch,uint32_t receivedMs){
  if(src.extd||src.rtr||src.identifier!=0x331u||(src.data_length_code!=6u&&src.data_length_code!=8u)||
     epoch==0u||uint32_t((uint32_t)millis()-receivedMs)>100u)return;
  if(!canTxBarrierMutex||xSemaphoreTake(canTxBarrierMutex,0)!=pdTRUE)return;
  const uint8_t bus=tlsscRestoreBus();
  if(bus!=0u&&tlsscRestoreEnabled&&tlsscRestoreTransportLocked(epoch)&&(src.data[0]&0x3fu)!=0x1bu&&
     (bus!=2u||twaiNonSummonAdmissionOpen())){
    twai_message_t out=src;out.flags=0;out.data[0]=(out.data[0]&0xc0u)|0x1bu;
    (void)tlsscRestoreTransmitLocked(out,bus);
  }
  xSemaphoreGive(canTxBarrierMutex);
}

