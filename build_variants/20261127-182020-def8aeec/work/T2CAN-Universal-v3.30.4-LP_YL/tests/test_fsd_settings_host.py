"""Production T2CAN Developer Test, composed TLSSC and persistent driver-door controls."""
from pathlib import Path
import os,re,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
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
#include "vehicle_profile.h"
#include "runtime_gate_pure.h"
using portMUX_TYPE=int;using esp_err_t=int;using String=std::string;
constexpr int portMUX_INITIALIZER_UNLOCKED=0,pdTRUE=1,portMAX_DELAY=-1,ESP_OK=0,ESP_ERR_INVALID_STATE=-1;
constexpr uint8_t CAN_TX_FRESH_PARTY=1,CAN_TX_FRESH_BOTH=3;
#define pdMS_TO_TICKS(x) (x)
static int canTxBarrierMutex=1,stateMux=0,nagCtxMux=0;
static uint32_t now=100,savedWord=0;static bool held=false,writeOk=true,passive=false,canTxAdministrativeHold=false,mcpReady=true,twaiReady=true,admission=true,apFresh=true;
static uint8_t activeVehicleProfile=3,activeVehicleTopology=2,dasAutopilotState4=0;static bool dasAutopilotStateValid=true;
bool activeProfileIsModelS2017(){return activeVehicleProfile==6;}
bool activeProfileUsesYlTopology(){return vehicleProfileUsesYlTopology(activeVehicleProfile);}
bool activeCanAIsBody(){return vehicleProfileCanAIsBody(activeVehicleProfile,activeVehicleTopology);}
bool activeCanBIsChassis(){return vehicleProfileCanBIsChassis(activeVehicleProfile,activeVehicleTopology);}
struct{uint32_t epoch=3;uint8_t freshMask=3;}canTxBarrierState;
static constexpr uint32_t NAG_SPEED_FRESH_MS=1000;
static struct{uint16_t vehicleSpeedRaw=625;bool vehicleSpeedValid=true;uint32_t lastVehicleSpeedMs=100;}nagCtx;
void portENTER_CRITICAL(int*){}void portEXIT_CRITICAL(int*){}
uint32_t millis(){return now;}bool canUsbPassive(){return passive;}
int xSemaphoreTake(int,int){if(held)return 0;held=true;return 1;}void xSemaphoreGive(int){assert(held);held=false;}
static bool r79ApDasFreshLocked(uint32_t){return apFresh;}
struct Preferences{bool begin(const char*,bool){return true;}uint32_t getUInt(const char*,uint32_t){return savedWord;}size_t putUInt(const char*,uint32_t v){if(!writeOk)return 0;savedWord=v;return 4;}void end(){}};
struct twai_message_t{bool extd=false,rtr=false;uint32_t identifier=0x3fd,flags=0;uint8_t data_length_code=8,data[8]={};};
static unsigned sent=0;static twai_message_t last;
bool autopilotControlAdmissionOpen(){return admission;}bool autopilotControlTransportReady(){return mcpReady&&twaiReady;}
template<class T>bool canTxBarrierAllowsMaskedPure(T s,uint32_t e,uint8_t mask){return s.epoch==e&&(s.freshMask&mask)==mask;}
int autopilotControlTransmitLocked(const twai_message_t*f,int){assert(held);last=*f;++sent;return ESP_OK;}
void canBTraceRecordTx(const twai_message_t*,int){}
static bool dcasComposeLocked(uint8_t,uint32_t,uint8_t,uint8_t*,uint32_t,uint32_t){return false;}
static void dcasRecordTransmit(uint8_t,esp_err_t){}
#include "fsd_settings.h"
struct{std::map<std::string,std::string> args;int status=0;bool hasArg(const char*k){return args.count(k);}String arg(const char*k){return args[k];}void send(int s,const char*,const char*){status=s;}}server;
bool httpBoolArg(const char*k,bool&v){const auto s=server.arg(k);if(s!="0"&&s!="1")return false;v=s=="1";return true;}
static void httpFsdSettingsStats(){server.status=200;}
'''
main=r'''
int main(){
 fsdSettingsValues=2;fsdSettingsEnabled=false;fsdSettingsDoorButton=true;
 assert(fsdSettingsSave(true,2,true));fsdSettingsLoad();assert(fsdSettingsEnabled&&fsdSettingsDoorButton&&fsdSettingsValues==2);
 assert(toggleFsdSettingsFromButton()&&!fsdSettingsEnabled);assert(toggleFsdSettingsFromButton()&&fsdSettingsEnabled);
 writeOk=false;assert(!toggleFsdSettingsFromButton()&&fsdSettingsEnabled);writeOk=true;
 // Real update handler: strict values, durable publication and independent door flag.
 server.args={{"enabled","1"},{"values","2"},{"driverDoorButton","1"}};httpFsdSettingsUpdate();assert(server.status==200&&fsdSettingsEnabled&&fsdSettingsDoorButton&&!held);
 auto previous=savedWord;writeOk=false;server.args["enabled"]="0";httpFsdSettingsUpdate();assert(server.status==503&&savedWord==previous&&fsdSettingsEnabled&&!held);writeOk=true;
 server.args["values"]="3";httpFsdSettingsUpdate();assert(server.status==400&&fsdSettingsEnabled);server.args["values"]="2";
 // FSD changes bit46 only; all former DCAS/offset/driving-profile fields stay stock.
 twai_message_t src;
 for(uint8_t value:{0u,2u})for(unsigned byte=0;byte<256;byte++){
  memset(src.data,byte,8);src.data[0]&=0xf8;src.data[7]|=0x80;fsdSettingsEnabled=true;fsdSettingsValues=value;
  const auto original=src;auto n=sent;assert(fsdSettingsTransmit(src,src,false,3,now)==ESP_OK&&sent==n+1);
  for(unsigned bit=0;bit<64;bit++){bool expected=(src.data[bit/8]>>(bit%8))&1;if(bit==46)expected=value!=0;assert(bool((last.data[bit/8]>>(bit%8))&1)==expected);}assert(memcmp(src.data,original.data,8)==0);
 }
 auto none=[&](){auto n=sent;fsdSettingsTransmit(src,src,false,3,now);assert(sent==n&&!held);};
 fsdSettingsEnabled=false;none();fsdSettingsEnabled=true;
 for(uint8_t mux:{1u,2u,3u}){src.data[0]=mux;none();}src.data[0]=0;
 src.data[7]=0;none();src.data[7]=0x80;src.extd=true;none();src.extd=false;src.rtr=true;none();src.rtr=false;src.data_length_code=7;none();src.data_length_code=8;
 passive=true;none();passive=false;canTxAdministrativeHold=true;none();canTxAdministrativeHold=false;
 admission=false;none();admission=true;now+=101;fsdSettingsTransmit(src,src,false,3,now-101);now=100;
 // Compose one MUX0 echo with TLSSC; a denied TLSSC never leaks its proposed bits.
 src={};src.data[7]=0x80;auto proposed=src;proposed.data[4]=0xc0;fsdSettingsValues=2;auto n=sent;
 assert(fsdSettingsTransmit(src,proposed,true,3,now)==ESP_OK&&sent==n+1&&last.data[4]==0xc0&&(last.data[5]&0x40));
 canTxBarrierState.freshMask=0;n=sent;assert(fsdSettingsTransmit(src,proposed,true,3,now)==ESP_ERR_INVALID_STATE&&sent==n+1&&last.data[4]==0&&(last.data[5]&0x40));canTxBarrierState.freshMask=3;
 // Keep Model S/X TLSSC routed by its existing transport, with no new FSD patch.
 activeVehicleProfile=6;activeVehicleTopology=1;src.identifier=proposed.identifier=0x3ee;n=sent;
 assert(fsdSettingsTransmit(src,src,false,3,now)!=ESP_OK&&sent==n);
 assert(fsdSettingsTransmit(src,proposed,true,3,now)==ESP_OK&&last.identifier==0x3ee&&last.data[4]==0xc0&&last.data[5]==0);
 server.args={{"enabled","1"},{"values","2"},{"driverDoorButton","1"}};httpFsdSettingsUpdate();assert(server.status==409&&!held);
 // BODY readback is receive-only and follows A in standard, B in YL/S/X.
 uint8_t data[8]={};data[4]=0xae;
 for(uint8_t p=1;p<=6;p++){
  activeVehicleProfile=p;activeVehicleTopology=vehicleProfileDefaultTopology(p);fsdDriverProfileSeen=false;const uint8_t bus=fsdDriverProfileBus();n=sent;
  fsdSettingsObserve(bus,0x286,5,data,3,now);assert(fsdDriverProfileSeen&&fsdDriverProfileIndex==14&&sent==n);
  data[4]=5;fsdSettingsObserve(bus==1?2:1,0x286,5,data,3,now);assert(fsdDriverProfileIndex==14);data[4]=0xae;
 }
 activeVehicleProfile=3;activeVehicleTopology=3;fsdDriverProfileSeen=false;fsdSettingsObserve(1,0x286,5,data,3,now);assert(!fsdDriverProfileSeen);
 activeVehicleTopology=2;
 // Driver door: AP OFF + fresh speed >5, checked on receipt and execution.
 fsdSettingsEnabled=true;fsdSettingsDoorButton=true;fsdSettingsValues=2;now=nagCtx.lastVehicleSpeedMs=1000;
 for(uint16_t raw:{0u,500u,562u}){nagCtx.vehicleSpeedRaw=raw;fsdSettingsDoorRequest();fsdSettingsDoorService();assert(fsdSettingsEnabled&&fsdDoorPending==0);}
 nagCtx.vehicleSpeedRaw=563;fsdSettingsDoorRequest();fsdSettingsDoorService();assert(!fsdSettingsEnabled);
 fsdSettingsEnabled=true;nagCtx.vehicleSpeedRaw=625;
 for(uint8_t ap:{3u,4u,5u,6u}){dasAutopilotState4=ap;fsdSettingsDoorRequest();fsdSettingsDoorService();assert(fsdSettingsEnabled);}dasAutopilotState4=0;
 fsdSettingsDoorRequest();nagCtx.vehicleSpeedRaw=562;fsdSettingsDoorService();assert(fsdSettingsEnabled&&fsdDoorPending==0);
 nagCtx.vehicleSpeedRaw=625;nagCtx.vehicleSpeedValid=false;fsdSettingsDoorRequest();assert(fsdDoorPending==0);nagCtx.vehicleSpeedValid=true;
 nagCtx.lastVehicleSpeedMs=now-1001;fsdSettingsDoorRequest();assert(fsdDoorPending==0);nagCtx.lastVehicleSpeedMs=now;
 fsdSettingsDoorRequest();writeOk=false;fsdSettingsDoorService();assert(fsdSettingsEnabled&&fsdDoorSaveFailures==1);writeOk=true;
 fsdSettingsDoorRequest();canTxBarrierState.epoch++;fsdSettingsDoorService();assert(fsdSettingsEnabled&&fsdDoorPending==0);
 nagCtx.vehicleSpeedRaw=500;assert(toggleFsdSettingsFromButton()&&!fsdSettingsEnabled); // S3XY remains independent of door speed.
}
'''
api=block((root/'web_api.h').read_text(encoding='utf8'),'static void httpFsdSettingsUpdate(')
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'fsd.cpp';out=Path(td)/'fsd';p.write_text(pre+api+main)
 subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-function','-I'+str(root),str(p),'-o',str(out)],check=True)
 subprocess.run([str(out)],check=True)
for file in ('vehicle_logic.h','can_runtime.h','web_api.h','s3xy_ble.h'):
 text=(root/file).read_text(encoding='utf8')
 for old in ('fsdLab','FsdLab','fsdDcasOff','fsdSpeedPct','fsdAutoOffset','/api/lab/fsd/'):
  assert old not in text,(file,old)
print('PASS actual Developer Test bit46-only composer, TLSSC preservation, settings API/NVS, BODY profile RX, door AP/speed gate, S3XY and retired code removal')
