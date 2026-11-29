#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL0\\T2CAN-Universal-v3.30.4-LP_YL\\build_variants\\20261129-174740-3e26c33c\\work\\T2CAN-Universal-v3.30.4-LP_YL\\tests\\test_tlssc_restore.cpp"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>
#include "vehicle_profile.h"
#include "runtime_gate_pure.h"
using portMUX_TYPE=int;using esp_err_t=int;
constexpr int portMUX_INITIALIZER_UNLOCKED=0,pdTRUE=1,ESP_OK=0,ESP_FAIL=-1,ESP_ERR_TIMEOUT=0x107,ESP_ERR_INVALID_STATE=0x103,CAN_TX_TRACE_SOURCE_DEFAULT=0;
constexpr uint8_t CAN_TX_FRESH_BOTH=3;
#define pdMS_TO_TICKS(x) (x)
int canTxBarrierMutex=1;bool held=false,inRx=false;
uint8_t activeVehicleProfile=3,activeVehicleTopology=2;
bool activeProfileTlsscRestoreSupported(){return vehicleProfileTlsscRestoreSupported(activeVehicleProfile);}
bool activeProfileUsesYlTopology(){return vehicleProfileUsesYlTopology(activeVehicleProfile);}
bool canTxAdministrativeHold=false,passive=false,mcpReady=true,twaiReady=true,admission=true,writeOk=true;
bool tlsscRestoreEnabled=true;
uint32_t now=100,mcpTxOk=0,mcpTxFail=0;uint8_t mcpTxFailConsecutive=0;
struct Barrier{uint32_t epoch=3;uint8_t freshMask=3;}canTxBarrierState;
uint32_t millis(){return now;}
bool canUsbPassive(){return passive;}
bool twaiNonSummonAdmissionOpen(){return admission;}
bool canTxBarrierAllowsMaskedPure(const Barrier&s,uint32_t e,uint8_t mask){return s.epoch==e&&(s.freshMask&mask)==mask;}
void portENTER_CRITICAL(int*){}void portEXIT_CRITICAL(int*){}
int xSemaphoreTake(int,int){if(held)return 0;held=true;return 1;}void xSemaphoreGive(int){assert(held);held=false;}
std::map<std::string,std::vector<uint8_t>> blobs;unsigned writes=0;
struct Preferences{
 bool begin(const char*n,bool){assert(!inRx&&std::string(n)=="features");return true;}
 size_t getBytesLength(const char*k){return blobs[k].size();}
 size_t getBytes(const char*k,void*p,size_t n){if(blobs[k].size()!=n)return 0;memcpy(p,blobs[k].data(),n);return n;}
 size_t putBytes(const char*k,const void*p,size_t n){assert(!held&&!inRx);++writes;if(!writeOk)return 0;const auto*q=(const uint8_t*)p;blobs[k]=std::vector<uint8_t>(q,q+n);return n;}
 void end(){}
};
struct twai_message_t{bool extd=false,rtr=false;uint32_t identifier=0x331,flags=0;uint8_t data_length_code=8,data[8]={};};
struct can_frame{uint32_t can_id=0;uint8_t can_dlc=0,data[8]={};};
struct MCP2515{enum ERROR{ERROR_OK,ERROR_FAIL,ERROR_ALLTXBUSY};};
unsigned sent=0;uint8_t last[8]={},lastDlc=0,lastBus=0;int txResult=ESP_OK;
void capture(const uint8_t*d,uint8_t dlc,uint8_t bus){assert(held);if(txResult!=ESP_OK)return;sent++;lastDlc=dlc;lastBus=bus;memcpy(last,d,dlc);}
struct{MCP2515::ERROR sendMessage(const can_frame*f){assert(f->can_id==0x331);capture(f->data,f->can_dlc,1);return txResult==ESP_OK?MCP2515::ERROR_OK:txResult==ESP_ERR_TIMEOUT?MCP2515::ERROR_ALLTXBUSY:MCP2515::ERROR_FAIL;}}Can_A;
int twai_transmit(const twai_message_t*f,int){assert(f->identifier==0x331&&!f->extd&&!f->rtr);capture(f->data,f->data_length_code,2);return txResult;}
void canATraceRecordTx(const can_frame*,McpTxResultReason,MCP2515::ERROR,int){}
void canBTraceRecordTx(const twai_message_t*,int,int){}
std::map<std::string,int64_t> numbers;
struct JsonWriterArduino{void beginObject(const char*){}void endObject(){}void boolean(const char*k,bool v){numbers[k]=v;}void u32(const char*k,uint32_t v){numbers[k]=v;}void i32(const char*k,int32_t v){numbers[k]=v;}void string(const char*,const char*){}};
#include "tlssc_restore.h"
#include "eap_anti_restart.h"
void boot(bool erase=true,uint8_t profile=3){
 if(erase){blobs.clear();writes=0;}activeVehicleProfile=profile;activeVehicleTopology=vehicleProfileDefaultTopology(profile);
 now=100;held=inRx=passive=canTxAdministrativeHold=false;mcpReady=twaiReady=admission=writeOk=tlsscRestoreEnabled=true;
 canTxBarrierState={3,3};txResult=ESP_OK;eapNrLoad();
}
void rx(uint8_t dlc=8){uint8_t data[8]={0xb4,1,2,3,4,5,6,7};inRx=true;eapNrObserve331(tlsscRestoreBus(),0x331,dlc,data,3,now);inRx=false;}
void seed(uint8_t dlc=8){rx(dlc);eapNrPersistFrame();assert(eapNrState.valid&&eapNrState.persisted&&writes==1);}
int main(){
 // Preserve classic same-bus echo and unrelated payload bits on every profile.
 for(uint8_t profile=1;profile<=6;++profile)for(uint8_t dlc:{6u,8u})for(unsigned v=0;v<256;++v){
  boot(true,profile);twai_message_t stock;stock.data_length_code=dlc;for(int i=0;i<8;i++)stock.data[i]=v+i;
  const auto original=stock;const auto n=sent;tlsscRestoreObserve(stock,3,now);assert(memcmp(stock.data,original.data,8)==0);
  if((v&63)==0x1b)assert(sent==n);else{assert(sent==n+1&&lastBus==tlsscRestoreBus()&&last[0]==((v&0xc0)|0x1b));for(unsigned i=1;i<dlc;i++)assert(last[i]==original.data[i]);}
 }
 boot();twai_message_t frame;frame.data[0]=0;
 auto noEcho=[&](twai_message_t f,uint32_t epoch,uint32_t ms){const auto n=sent;tlsscRestoreObserve(f,epoch,ms);assert(sent==n);};
 frame.extd=true;noEcho(frame,3,now);frame.extd=false;frame.rtr=true;noEcho(frame,3,now);frame.rtr=false;frame.data_length_code=7;noEcho(frame,3,now);frame.data_length_code=8;
 noEcho(frame,0,now);noEcho(frame,2,now);noEcho(frame,3,now-101);
 tlsscRestoreEnabled=false;noEcho(frame,3,now);tlsscRestoreEnabled=true;
 // Cache validation, deferred flash, once per boot, route/profile/DLC binding.
 for(uint8_t profile=1;profile<=6;profile++)for(uint8_t dlc:{6u,8u}){
  boot(true,profile);rx(dlc);assert(writes==0);eapNrPersistFrame();assert(writes==1);rx(dlc);eapNrPersistFrame();assert(writes==1);
  boot(false,profile);assert(eapNrState.valid&&!eapNrState.stockSeen);const auto n=sent;eapNrTick();assert(sent==n+1&&lastBus==tlsscRestoreBus()&&lastDlc==dlc&&last[0]==0x9b);
  boot(false,profile==1?3:1);assert(!eapNrState.valid);
 }
 boot();uint8_t data[8]={};
 for(int bad=0;bad<7;bad++){
  eapNrObserve331(bad==0?1:2,bad==1?0x80000331u:0x331u,bad==2?7:8,bad==3?nullptr:data,bad==4?0:bad==5?2:3,bad==6?now-101:now);
 }assert(!eapNrState.valid);
 auto n=sent;eapNrTick();assert(sent==n); // Never fabricate a payload.
 rx();eapNrTick();assert(sent==n);now+=1999;eapNrTick();assert(sent==n);now+=100;eapNrTick();assert(sent==n+1);
 // Stock on the wrong bus cannot pause the current route.
 boot();seed();boot(false);rx();now+=2000;eapNrTick();assert(eapNrState.replayOk==1);
 // Cached replay may start on quiet buses, but retains all readiness/passive/admin gates.
 boot();seed();boot(false);canTxBarrierState.freshMask=0;eapNrTick();assert(eapNrState.replayOk==1);
 now+=100;tlsscRestoreEnabled=false;n=sent;eapNrTick();assert(sent==n);tlsscRestoreEnabled=true;
 for(int reason=0;reason<5;reason++){
  now+=100;passive=reason==0;canTxAdministrativeHold=reason==1;mcpReady=reason!=2;twaiReady=reason!=3;admission=reason!=4;
  eapNrTick();assert(sent==n);
 }passive=canTxAdministrativeHold=false;mcpReady=twaiReady=admission=true;
 // Busy native TWAI and MCP2515 yield without consuming the replay limit/failing.
 for(uint8_t profile:{1u,3u}){
  boot(true,profile);seed();boot(false,profile);txResult=ESP_ERR_TIMEOUT;auto fail=tlsscRestoreTxFail;eapNrTick();
  assert(eapNrState.replayBusy==1&&eapNrState.burst==0&&tlsscRestoreTxFail==fail);JsonWriterArduino jw;eapNrStatsAppend(jw);assert(numbers["lastErr"]==0x107);
  txResult=ESP_OK;now+=100;eapNrTick();assert(eapNrState.replayOk==1&&eapNrState.burst==1);
 }
 boot();seed();boot(false);held=true;eapNrTick();held=false;assert(eapNrState.replayBusy==1&&eapNrState.burst==0);
 // 100 ms cadence, hard 60 s / 600 attempts, no catch-up bursts.
 boot();seed();boot(false);now=0;eapNrTick();assert(eapNrState.replayOk==1);
 for(unsigned i=1;i<600;i++){now=i*100;eapNrTick();eapNrTick();}assert(eapNrState.replayOk==600);
 now=60000;n=sent;eapNrTick();assert(sent==n);
 boot();seed();boot(false);eapNrTick();now+=60000;eapNrTick();assert(eapNrState.expired);now=50;eapNrTick();assert(eapNrState.expired);
 boot();seed();boot(false);now=UINT32_MAX-50;eapNrTick();now+=100;eapNrTick();assert(eapNrState.replayOk==2);
 // NVS save retry is deferred and bounded; untagged historical caches are rejected.
 boot();rx();writeOk=false;eapNrPersistFrame();assert(writes==1&&!eapNrState.persisted);eapNrPersistFrame();assert(writes==1);now+=1000;writeOk=true;eapNrPersistFrame();assert(writes==2&&eapNrState.persisted);
 boot();blobs["eapFrame"]={1,2,3};eapNrLoad();assert(!eapNrState.valid);
 boot();seed();activeVehicleTopology=0;eapNrLoad();assert(!eapNrState.valid);
 puts("PASS real T2CAN Restore echo/cache/replay: six profiles, both buses, DLC6/8, gates, flash deferral, freshness, cadence, bounds, busy errors and rollover");
}
