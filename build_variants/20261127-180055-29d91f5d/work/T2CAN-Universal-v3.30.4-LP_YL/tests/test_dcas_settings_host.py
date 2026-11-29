"""Exercise real PR33 bit policy, settings API and FSD/TLSSC composers on host fakes."""
from pathlib import Path
import os,re,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
p4=(root/'p4_can.h').exists()
def block(s,sig):
 a=s.index(sig);start=s.index('{',a);depth=0
 for m in re.finditer(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]',s[start:],re.S):
  if m[0]=='{':depth+=1
  elif m[0]=='}':
   depth-=1
   if depth==0:return s[a:start+m.end()]
 raise AssertionError(sig)
pre=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>
#include "vehicle_profile.h"
#include "runtime_gate_pure.h"
using String=std::string;using portMUX_TYPE=int;using esp_err_t=int;
constexpr int portMUX_INITIALIZER_UNLOCKED=0,pdTRUE=1,portMAX_DELAY=-1,ESP_OK=0,ESP_FAIL=-1,ESP_ERR_INVALID_STATE=0x103,ESP_ERR_TIMEOUT=0x107,CAN_TX_TRACE_SOURCE_DEFAULT=0;
constexpr uint8_t CAN_TX_FRESH_PARTY=1,CAN_TX_FRESH_VH=2,CAN_TX_FRESH_BOTH=3,P4_BODY=0,P4_CHASSIS=1,P4_PARTY=2,P4_CAN_COUNT=3;
#define pdMS_TO_TICKS(x) (x)
static int canTxBarrierMutex=1,stateMux=0,nagCtxMux=0;static bool held=false,rx=false,writeOk=true;
static uint32_t now=10000,lastDASStatusMillis=now;
static uint8_t activeVehicleProfile=3,activeVehicleTopology=vehicleProfileDefaultTopology(3),dasAutopilotState4=3;
static bool dasAutopilotStateValid=true,canTxAdministrativeHold=false,passive=false,mcpReady=true,twaiReady=true,admission=true;
static int txError=ESP_OK;static bool parkBlocked=false;bool p4CanParkTxBlocked(){return parkBlocked;}bool parkTxIsBlocked(){return parkBlocked;}
static struct{uint32_t epoch=3;uint8_t freshMask=3;}canTxBarrierState;
static constexpr uint32_t NAG_SPEED_FRESH_MS=1000;
static struct{uint16_t vehicleSpeedRaw=625;bool vehicleSpeedValid=true;uint32_t lastVehicleSpeedMs=10000;}nagCtx;
static bool p4CanOnline[3]={true,true,true},p4CanPassive[3]={};
uint8_t p4CanBusA(){return activeVehicleProfile==1?P4_PARTY:P4_BODY;}
uint8_t p4CanBusB(){return activeVehicleProfile==1?P4_BODY:P4_CHASSIS;}
bool activeProfileIsYl(){return activeVehicleProfile==1;}bool activeProfileIsModelS2017(){return activeVehicleProfile==6;}
bool activeProfileUsesYlTopology(){return activeVehicleProfile==1||activeVehicleProfile==6;}
bool activeCanBIsChassis(){return vehicleProfileCanBIsChassis(activeVehicleProfile,activeVehicleTopology);}
bool activeCanAIsBody(){return vehicleProfileCanAIsBody(activeVehicleProfile,activeVehicleTopology);}
bool p4CanAllRunning(){return mcpReady&&twaiReady;}
uint32_t millis(){return now;}bool canUsbPassive(){return passive;}bool twaiNonSummonAdmissionOpen(){return admission;}
void portENTER_CRITICAL(int*){}void portEXIT_CRITICAL(int*){}
int xSemaphoreTake(int,int){if(held)return 0;held=true;return 1;}void xSemaphoreGive(int){assert(held);held=false;}
template<class T>bool canTxBarrierAllowsMaskedPure(T s,uint32_t epoch,uint8_t mask){return s.epoch==epoch&&(s.freshMask&mask)==mask;}
std::map<std::string,uint32_t> nvs;static unsigned writes=0;
struct Preferences{
 bool begin(const char*,bool){assert(!rx);return true;}
 uint32_t getUInt(const char*k,uint32_t d){return nvs.count(k)?nvs[k]:d;}
 uint16_t getUShort(const char*k,uint16_t d){return getUInt(k,d);}uint8_t getUChar(const char*k,uint8_t d){return getUInt(k,d);}
 size_t putUInt(const char*k,uint32_t v){assert(!held);++writes;if(!writeOk)return 0;nvs[k]=v;return sizeof(uint32_t);}
 void end(){}
};
struct twai_message_t{bool extd=false,rtr=false;uint32_t identifier=0x3fd,flags=0;uint8_t data_length_code=8,data[8]={};};
struct CanFrame{uint8_t bus=0;uint32_t can_id=0;uint8_t can_dlc=8,data[8]={};};
struct can_frame{uint32_t can_id=0;uint8_t can_dlc=8,data[8]={};};
struct Capture{uint8_t bus;uint8_t data[8];};static std::vector<Capture> sent;
int capture(uint8_t bus,const uint8_t *data){assert(held);if(txError==ESP_OK){Capture c={};c.bus=bus;memcpy(c.data,data,8);sent.push_back(c);}return txError;}
int p4CanSendFrame(const CanFrame*f){return capture(f->bus,f->data);}
int p4CanSendB(const twai_message_t*f,int){return capture(p4CanBusB(),f->data);}
struct MCP2515{enum ERROR{ERROR_OK,ERROR_FAIL,ERROR_ALLTXBUSY};};
uint32_t mcpTxOk=0,mcpTxFail=0;uint8_t mcpTxFailConsecutive=0;
struct{MCP2515::ERROR sendMessage(const can_frame*f){capture(1u,f->data);return txError==ESP_OK?MCP2515::ERROR_OK:txError==ESP_ERR_TIMEOUT?MCP2515::ERROR_ALLTXBUSY:MCP2515::ERROR_FAIL;}}Can_A;
int twai_transmit(const twai_message_t*f,int){return capture(2u,f->data);}
void canATraceRecordTx(const can_frame*,McpTxResultReason,MCP2515::ERROR,int){}void canBTraceRecordTx(const twai_message_t*,int){}
static bool r79ApDasFreshLocked(uint32_t){return true;}
bool autopilotControlTransportReady(){return mcpReady&&twaiReady;}bool autopilotControlAdmissionOpen(){return admission;}
int autopilotControlTransmitLocked(const twai_message_t*f,int){return capture(activeProfileIsModelS2017()?1u:2u,f->data);}
std::map<std::string,int64_t> fields;
struct JsonWriterArduino{JsonWriterArduino(String&){}void boolean(const char*k,bool v){fields[k]=v;}void u32(const char*k,uint32_t v){fields[k]=v;}void i32(const char*k,int32_t v){fields[k]=v;}void finish(){}};
esp_err_t parkTxTwaiTransmit(const twai_message_t *f,int wait){return parkBlocked?ESP_ERR_INVALID_STATE:twai_transmit(f,wait);}
MCP2515::ERROR parkTxMcpSend(const can_frame *f){return parkBlocked?MCP2515::ERROR_FAIL:Can_A.sendMessage(f);}
#include "dcas_settings.h"
#include "fsd_settings.h"
struct Server{std::map<std::string,std::string> values;int status=0;bool hasArg(const char*k){return values.count(k);}String arg(const char*k){return values[k];}int args(){return values.size();}void send(int s,const char*,const String&){status=s;}}server;
'''
if p4:pre=pre.replace('McpTxResultReason','int')
main=r'''
void stock(uint8_t bus,uint8_t mux,uint8_t byte1=0xcf,uint8_t byte7=0xf0){uint8_t data[8]={uint8_t(0x80|mux),byte1,0x33,0x44,0x55,0x66,0x77,byte7};rx=true;dcasObserve(bus,0x3fd,8,false,false,data,3,now);rx=false;}
void profile(uint8_t id){activeVehicleProfile=id;activeVehicleTopology=vehicleProfileDefaultTopology(id);}
int main(){
 dcasLoad();assert(dcasSnapshot().clear&&!dcasSnapshot().offsetEnabled&&dcasSnapshot().percent==10&&dcasSnapshot().profile==255);
 // Same fields and byte masks as the PR, preserving all unrelated bits.
 uint8_t bytes[8]={0x80,0xcf,0,0,0,0,0,0xf0};auto c=dcasSnapshot();
 for(unsigned bit=0;bit<64;bit++){
  uint8_t out[8];memcpy(out,bytes,8);held=true;assert(dcasComposeLocked(dcasBusB(),0x3fd,8,out,3,now));held=false;
  bool expected=(bytes[bit/8]>>(bit%8))&1;if(bit==60)expected=false;assert(bool((out[bit/8]>>(bit%8))&1)==expected);
 }
 c.profile=3;c.offsetEnabled=true;assert(dcasSave(c));stock(dcasBusA(),2,0xca,0x80);assert(sent.back().data[7]==0xb0&&sent.back().data[1]==0xca); // Mad Max, percent untouched.
 c.profile=255;assert(dcasSave(c));auto n=sent.size();stock(dcasBusA(),2);assert(sent.size()==n);
 c.clear=false;assert(dcasSave(c));
 for(uint8_t percent:{0u,5u,10u}){c.percent=percent;assert(dcasSave(c));stock(dcasBusB(),2);assert(sent.back().data[1]==uint8_t(0xc0|percent)&&sent.back().data[7]==0xf0);}
 // Every non-S/X profile is eligible; YL only uses PARTY/A, never the isolated controller.
 for(uint8_t id=1;id<=6;id++){
  profile(id);const bool allowed=dcasSupported();c.clear=true;c.profile=3;dcasConfig=c;n=sent.size();stock(dcasBusA(),2,5,0x80);assert(sent.size()==n+(allowed?1:0));
  n=sent.size();stock(dcasBusB(),2,5,0x80);assert(sent.size()==n+(allowed&&id!=1?1:0));
  if(id==1){n=sent.size();stock(1,2,5,0x80);assert(sent.size()==n);} // P4 extra CHASSIS (and T2 A duplicate) is not an additional native route.
 }
 profile(3);dcasConfig=c;
 // Native MUX0 has exactly one common FSD/TLSSC/DCAS clone; DCAS is independent of Enable.
 twai_message_t src;src.data[7]=0xf0;auto proposed=src;proposed.data[4]|=0xc0;fsdSettingsEnabled=false;n=sent.size();
 assert(fsdSettingsTransmit(src,proposed,true,3,now)==ESP_OK&&sent.size()==n+1);assert(sent.back().data[4]==0xc0&&sent.back().data[7]==0xe0);
 fsdSettingsEnabled=true;fsdSettingsValues=2;n=sent.size();assert(fsdSettingsTransmit(src,proposed,true,3,now)==ESP_OK&&sent.size()==n+1);assert(sent.back().data[5]&0x40);
 fsdSettingsEnabled=false;canTxBarrierState.freshMask=CAN_TX_FRESH_VH;n=sent.size();
 assert(fsdSettingsTransmit(src,proposed,true,3,now)==ESP_ERR_INVALID_STATE&&sent.size()==n+1&&sent.back().data[4]==0);canTxBarrierState.freshMask=3;
 // AP must already be active and fresh at final send, including after disengagement.
 for(uint8_t state:{0u,1u,2u,7u,15u}){dasAutopilotState4=state;n=sent.size();stock(dcasBusA(),0);stock(dcasBusB(),2);fsdSettingsTransmit(src,src,false,3,now);assert(sent.size()==n);}
 for(uint8_t state:{3u,4u,5u,6u}){dasAutopilotState4=state;n=sent.size();stock(dcasBusA(),0);assert(sent.size()==n+1);}
 lastDASStatusMillis=now-3000;n=sent.size();stock(dcasBusA(),0);assert(sent.size()==n+1);lastDASStatusMillis=now-3001;n=sent.size();stock(dcasBusA(),0);stock(dcasBusB(),2);assert(sent.size()==n);lastDASStatusMillis=now;
 dasAutopilotStateValid=false;n=sent.size();stock(dcasBusA(),0);assert(sent.size()==n);dasAutopilotStateValid=true;
 // Transport and frame guards, including passive mode and epoch/age changes.
 for(int why=0;why<4;why++){passive=why==0;canTxAdministrativeHold=why==1;admission=why!=2;canTxBarrierState.freshMask=why==3?0:3;n=sent.size();stock(dcasBusB(),2);assert(sent.size()==n);}passive=canTxAdministrativeHold=false;admission=true;canTxBarrierState.freshMask=3;
 uint8_t data[8]={0x82,0,0,0,0,0,0,0x80};
 for(int bad=0;bad<7;bad++){n=sent.size();dcasObserve(dcasBusA(),bad==0?0x3ee:0x3fd,bad==1?7:8,bad==2,bad==3,bad==4?nullptr:data,bad==5?2:3,bad==6?now-101:now);assert(sent.size()==n);}
 held=true;n=sent.size();stock(dcasBusA(),2);held=false;assert(sent.size()==n);
 if(dcasPolicyBlocked()==false){parkBlocked=true;if(dcasPolicyBlocked()){n=sent.size();stock(dcasBusA(),0);stock(dcasBusB(),2);assert(sent.size()==n);}parkBlocked=false;}
 // Malformed settings never publish; multi-field updates save atomically.
 server.values={{"dcas","0"},{"enabled","1"},{"percent","5"},{"profile","4"}};httpMaxOffsetUpdate();assert(server.status==200&&dcasSnapshot().percent==5&&!dcasSnapshot().clear);
 const auto previous=dcasSnapshot();writeOk=false;server.values={{"dcas","1"},{"percent","10"}};httpMaxOffsetUpdate();assert(server.status==503&&dcasSnapshot().percent==previous.percent&&!dcasSnapshot().clear);writeOk=true;
 for(const char *invalid:{"15","20","25","30","256","-1","junk"}){server.values={{"percent",invalid}};httpMaxOffsetUpdate();assert(server.status==400);}
 server.values={{"profile","256"}};httpMaxOffsetUpdate();assert(server.status==400);server.values={{"dcas","1"},{"extra","1"}};httpMaxOffsetUpdate();assert(server.status==400);
 for(unsigned percent:{15u,20u,25u,30u}){nvs.clear();nvs["maxoff"]=(percent<<8)|1u;dcasLoad();assert(dcasSnapshot().offsetEnabled&&dcasSnapshot().percent==10);}
 profile(6);server.values={{"dcas","1"}};httpMaxOffsetUpdate();assert(server.status==409);profile(3);
 // ADDW is independent of Clear DCAS, profile, offset and the FSD master.
 profile(3);DcasConfig addw;addw.clear=false;addw.offsetEnabled=false;addw.profile=255;addw.addw=true;
 assert(dcasSave(addw));dcasConfig={};dcasLoad();assert(dcasSnapshot().addw&&!dcasSnapshot().clear);
 uint8_t addwRaw[8]={0x80,0x95,0xaa,0x55,0x33,0x26,0x77,0xf0};
 fsdSettingsEnabled=false;
 for(uint8_t model:{1u,2u,3u,4u,5u,6u}){
  profile(model);
  for(uint8_t bus:{1u,2u})for(uint8_t ap=0;ap<16;++ap){
   dasAutopilotState4=ap;lastDASStatusMillis=now;dasAutopilotStateValid=true;
   const bool expected=model!=6u&&ap>=3u&&ap<=6u;
   uint8_t out[8];memcpy(out,addwRaw,8);held=true;
   const bool echo=dcasComposeLocked(bus,0x3fd,8,out,3,now);held=false;assert(echo==expected);
   for(unsigned bit=0;bit<64;++bit){const bool value=(out[bit/8]>>(bit%8))&1u;
    assert(value==(expected&&bit==62u?false:bool((addwRaw[bit/8]>>(bit%8))&1u)));}
   // Actual producer caches original first; native MUX0 emits one shared clone.
   n=sent.size();dcasObserve(bus,0x3fd,8,false,false,addwRaw,3,now);
   if(bus==2u){twai_message_t frame;memcpy(frame.data,addwRaw,8);fsdSettingsTransmit(frame,frame,false,3,now);}
   assert(sent.size()==n+(expected?1u:0u));
   if(expected){assert(sent.back().bus==bus&&(sent.back().data[7]&0x40u)==0u);dcasStatsJson();assert(fields[bus==1u?"aAddw":"bAddw"]==1);}
  }
 }
 profile(3);dasAutopilotState4=3;lastDASStatusMillis=now;
 // Already-zero stock still echoes while ON; OFF leaves it and all other bits stock.
 uint8_t zero[8];memcpy(zero,addwRaw,8);zero[7]&=~0x40u;n=sent.size();stock(dcasBusA(),0,zero[1],zero[7]);assert(sent.size()==n+1);
 addw.addw=false;assert(dcasSave(addw));n=sent.size();stock(dcasBusA(),0);assert(sent.size()==n);
 addw.addw=true;assert(dcasSave(addw));
 for(unsigned why=0;why<9;++why){
  uint8_t out[8];memcpy(out,addwRaw,8);const auto original=canTxBarrierState;
  n=sent.size();dasAutopilotStateValid=why!=0;lastDASStatusMillis=why==1?now-3001:now;
  passive=why==2;canTxAdministrativeHold=why==3;parkBlocked=why==4;
  if(why==5)canTxBarrierState.freshMask=0;
  const uint32_t epoch=why==6?2u:3u,stamp=why==7?now-101u:now;
  if(why==8)out[0]=0x81u;
  held=true;assert(!dcasComposeLocked(1,0x3fd,8,out,epoch,stamp));held=false;
  assert(sent.size()==n);canTxBarrierState=original;passive=canTxAdministrativeHold=parkBlocked=false;
 }
 dasAutopilotStateValid=true;lastDASStatusMillis=now;
 // ADDW, DCAS, TLSSC and FSD compose into a single native echo.
 addw.clear=true;assert(dcasSave(addw));fsdSettingsEnabled=true;fsdSettingsValues=2;
 twai_message_t combined;memcpy(combined.data,addwRaw,8);auto proposedAddw=combined;proposedAddw.data[4]|=0xc0u;
 n=sent.size();dcasObserve(2,0x3fd,8,false,false,combined.data,3,now);assert(sent.size()==n);
 assert(fsdSettingsTransmit(combined,proposedAddw,true,3,now)==ESP_OK&&sent.size()==n+1);
 assert((sent.back().data[4]&0xc0u)==0xc0u&&(sent.back().data[5]&0x40u)&&sent.back().data[7]==0xa0u);
 fsdSettingsEnabled=false;
 // Existing packed settings remain valid with the new flag OFF by default.
 nvs["dcasCfg"]=0x80ff0a01u;dcasLoad();assert(!dcasSnapshot().addw&&dcasSnapshot().clear&&dcasSnapshot().percent==10);
 server.values={{"addw","1"}};httpMaxOffsetUpdate();assert(server.status==200&&dcasSnapshot().addw);
 const auto savedAddw=dcasSnapshot();writeOk=false;server.values={{"addw","0"}};httpMaxOffsetUpdate();assert(server.status==503&&dcasSnapshot().addw==savedAddw.addw);writeOk=true;
 for(const char *bad:{"2","-1","","yes"}){server.values={{"addw",bad}};httpMaxOffsetUpdate();assert(server.status==400&&dcasSnapshot().addw);}
 server.values={{"addw","0"}};httpMaxOffsetUpdate();assert(server.status==200&&!dcasSnapshot().addw);
 // Original MUX0/MUX2 readback remains separately available with traffic interleaved.
 stock(dcasBusA(),0,5,0xf0);stock(dcasBusA(),2,5,0x90);dcasStatsJson();assert(fields["aDcas"]==1&&fields["aOffset"]==5&&fields["aProfile"]==1);
}
'''
# The isolated-controller assertion applies only to P4, where bus1 is the extra YL CHASSIS.
if not p4:main=main.replace('if(id==1){n=sent.size();stock(1,2,5,0x80);assert(sent.size()==n);}','if(id==1){n=sent.size();stock(0,2,5,0x80);assert(sent.size()==n);}')
s=(root/'web_api.h').read_text(encoding='utf8');api='\n'.join(block(s,x) for x in ['static bool dcasParseNumber(', 'static void httpMaxOffsetStats(', 'static void httpMaxOffsetUpdate('])
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'dcas.cpp';out=Path(td)/'dcas';p.write_text(pre+api+main)
 subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation','-I'+str(root),str(p),'-o',str(out)],check=True)
 subprocess.run([str(out)],check=True)
print('PASS ADDW bit62 on both buses (including YL), AP-only echo, originals, persistence, single FSD/TLSSC/DCAS clone; PR33 producer, both bus adapters, YL/SX policy, AP states/freshness, frame guards, independent modes, atomic persistence and strict API')
