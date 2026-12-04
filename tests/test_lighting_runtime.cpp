#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <map>
using portMUX_TYPE=int;using esp_err_t=int;
constexpr int portMUX_INITIALIZER_UNLOCKED=0,pdTRUE=1,ESP_OK=0,ESP_FAIL=-1,ESP_ERR_INVALID_STATE=-2;
constexpr uint8_t P4_BODY=0,P4_CHASSIS=1,STALK_IDLE=0,TURN_SIGNAL_STALK=1;
#define pdMS_TO_TICKS(x) (x)
int canTxBarrierMutex=1,stateMux=0,nagCtxMux=0,blinkAMux=0;bool held=false,ready=true,passive=false,canTxAdministrativeHold=false,admission=true;
static uint32_t barrierTakes=0;
uint32_t now=100;struct{uint32_t epoch=3;}canTxBarrierState;
bool barrierOpen=true,twaiReady=true;bool &mcpReady=ready;constexpr uint8_t CAN_TX_FRESH_BOTH=3;
bool canTxBarrierAllowsMaskedPure(decltype(canTxBarrierState)&,uint32_t,uint8_t){return barrierOpen;}
uint8_t activeVehicleProfile=2,activeVehicleTopology=2;constexpr uint8_t VEHICLE_MODEL_YL=1;
bool activeProfileIsModelS2017(){return activeVehicleProfile==6;}
bool activeCanAIsBody(){return activeVehicleTopology==2;}
bool gateAPActive=true,dasAutopilotStateValid=true;uint8_t dasAutopilotState4=3,gear118Raw=4,activeTurn=0,activeTurnSignalVariant=1;
uint32_t lastDASStatusMillis=100,gear118Ms=100;
struct{bool vehicleSpeedValid=true;uint32_t lastVehicleSpeedMs=100;uint16_t vehicleSpeedRaw=1000;}nagCtx;
struct{uint8_t pendingDir=0;}blinkerTxRequestState;
void portENTER_CRITICAL(int*){}void portEXIT_CRITICAL(int*){}
int xSemaphoreTake(int,int){++barrierTakes;if(held)return 0;held=true;return 1;}void xSemaphoreGive(int){assert(held);held=false;}
uint32_t millis(){return now;}bool canUsbPassive(){return passive;}bool p4CanAllRunning(){return ready;}
uint8_t p4CanBusB(){return 1;}bool twaiNonSummonAdmissionOpen(){return admission;}
void vTaskDelay(int){}
using TaskHandle_t=void*;
constexpr uint32_t portMAX_DELAY=UINT32_MAX;
struct LightingTaskStopped{};
static TaskHandle_t currentWorker=reinterpret_cast<TaskHandle_t>(uintptr_t(1));
static uint32_t pendingNotifications=0,notificationCount=0;
static std::vector<uint32_t> workerWaits;
static void (*workerWaitHook)(uint32_t)=nullptr;
TaskHandle_t xTaskGetCurrentTaskHandle(){return currentWorker;}
void xTaskNotifyGive(TaskHandle_t worker){assert(worker==currentWorker&&!held);++pendingNotifications;++notificationCount;}
uint32_t ulTaskNotifyTake(int clear,uint32_t timeout){
 assert(!held);workerWaits.push_back(timeout);
 if(workerWaitHook)workerWaitHook(timeout);
 else if(timeout==portMAX_DELAY&&!pendingNotifications)throw LightingTaskStopped{};
 uint32_t count=pendingNotifications;if(clear)pendingNotifications=0;
 if(!count&&timeout!=portMAX_DELAY)now+=timeout;
 return count;
}

struct CanFrame{uint32_t can_id=0;uint8_t can_dlc=0,bus=0,data[8]={};};
std::vector<CanFrame> sent;bool txSuccess=true;
struct can_frame{uint32_t can_id=0;uint8_t can_dlc=0,data[8]={};};
struct twai_message_t{uint32_t identifier=0;uint8_t data_length_code=0,data[8]={};};
struct MCP2515{enum ERROR{ERROR_OK,ERROR_FAIL};};
constexpr int CAN_TX_TRACE_SOURCE_DEFAULT=0;
uint32_t mcpTxOk=0,mcpTxFail=0;uint8_t mcpTxFailConsecutive=0;
void canATraceRecordTx(const can_frame*,int,MCP2515::ERROR,int){}
void canBTraceRecordTx(const twai_message_t*,int,int){}
struct{MCP2515::ERROR sendMessage(const can_frame*f){assert(held);CanFrame out;out.can_id=f->can_id;out.can_dlc=f->can_dlc;out.bus=0;memcpy(out.data,f->data,f->can_dlc);sent.push_back(out);return txSuccess?MCP2515::ERROR_OK:MCP2515::ERROR_FAIL;}}Can_A;
int twai_transmit(const twai_message_t*f,int){assert(held);CanFrame out;out.can_id=f->identifier;out.can_dlc=f->data_length_code;out.bus=1;memcpy(out.data,f->data,f->data_length_code);sent.push_back(out);return txSuccess?ESP_OK:ESP_FAIL;}

uint32_t savedConfig=0;bool writeOk=true;
struct Preferences{bool begin(const char*,bool){return true;}uint32_t getUInt(const char*,uint32_t){return savedConfig;}size_t putUInt(const char*,uint32_t v){if(!writeOk)return 0;savedConfig=v;return 4;}void end(){}};
MCP2515::ERROR parkTxMcpSend(const can_frame*f){return Can_A.sendMessage(f);}
int parkTxTwaiTransmit(const twai_message_t*f,int wait){return twai_transmit(f,wait);}
#include "runtime_gate_pure.h"
#include "lighting/lighting_runtime.h"
struct String:std::string{using std::string::string;String(std::string s):std::string(s){}int toInt()const{return std::stoi(*this);}};
struct{std::map<std::string,String> args;int status=0;bool hasArg(const char*k){return args.count(k);}String arg(const char*k){return args[k];}void send(int code,const char*,const String&){status=code;}}server;
struct JsonWriterArduino{JsonWriterArduino(String&){}void boolean(const char*,bool){}void u32(const char*,uint32_t){}void string(const char*,const char*){}void finish(){}};
bool httpBoolArg(const char*k,bool &out){auto v=server.arg(k);if(v!="0"&&v!="1")return false;out=v=="1";return true;}
#include "lighting/lighting_web.h"
void fresh(){lastDASStatusMillis=gear118Ms=nagCtx.lastVehicleSpeedMs=now;}
void stalk(uint8_t push,uint8_t turn=0,uint8_t bus=0){uint8_t d[4]={0,0xc7,0xb0,0x31};d[1]|=push<<4;d[2]|=turn;d[0]=leftStalkChecksumPure(d,7);lightingObserve(bus,0x249,4,d,3,now);}
void dark(){uint8_t d[8]={};lightingObserve(0,0x3f5,8,d,3,now);}
void body(){uint8_t d[8]={0xf1,0x09,0x20,0xa1,0x42,0xa9,0x35,0};d[7]=teslaAdditiveChecksumPure(0x3e9,d);lightingObserve(0,0x3e9,8,d,3,now);}
void pedal(bool pressed,bool hard){uint8_t d[8]={};d[2]=pressed?2:0;d[3]=hard?81:0;lightingObserve(1,0x39d,5,d,3,now);}
void reset(){lightingWorkerHandle=nullptr;lightingCleanupArmed=false;lightingCleanupMs=0;pendingNotifications=notificationCount=barrierTakes=0;workerWaits.clear();workerWaitHook=nullptr;lightingState={};sent.clear();now=100;fresh();gateAPActive=true;lightingPermission=false;lightingBrakeMode=0;lightingHighStrobePermission=lightingRearFogPermission=false;canTxAdministrativeHold=false;activeTurnSignalVariant=1;txSuccess=ready=true;passive=false;activeTurn=0;canTxBarrierState.epoch=3;activeVehicleProfile=2;activeVehicleTopology=2;lightingTaskReady=true;barrierOpen=true;twaiReady=true;admission=true;}
void rawStalk(uint8_t dir,uint8_t counter){uint8_t d[4]={0,uint8_t(0xc0u|(dir<<4)|counter),0xb0,0x31};d[0]=leftStalkChecksumPure(d,counter);lightingObserve(0,0x249,4,d,3,now);}
void scroll(bool held,uint8_t mux=1,uint8_t bus=0){uint8_t d[8]={mux,uint8_t(held?0x20:0),uint8_t(held?0x3f:0),0,0,0,0,0x80};lightingObserve(bus,0x3c2,8,d,3,now);}
void fogTemplate(){uint8_t d[8]={0x54,0x23,0x11,0x87,0x42,0x98,0xba,0xdc};lightingObserve(0,0x273,8,d,3,now);}
void armHigh(){rawStalk(0,0);for(uint8_t i=0;i<3;i++){now+=100;rawStalk(1,2*i+1);if(i<2){now+=100;rawStalk(0,2*i+2);}}}
// SCCM at 10 Hz holding `dir`, worker every 5 ms; returns flashes started.
// Every strobe frame must leave the SCCM's next three counters alone.
static uint8_t sccmCounter=6;
static int strobeDrive(uint32_t ms,uint8_t dir){
 int flashes=0;
 for(uint32_t t=1;t<=ms;t++){
  now++;if(now%100==0){rawStalk(dir,sccmCounter);sccmCounter=(sccmCounter+1)&15;}
  if(now%5)continue;
  const size_t before=sent.size();const bool was=lightingState.strobe.highSent&&lightingState.strobe.highLevel;lightingService();
  if(sent.size()==before)continue;
  const auto &f=sent.back();assert(f.can_id==0x249&&(((f.data[1]&15)-sccmCounter)&15)>=3);
  if((f.data[1]&0x30)==0x10&&!was)flashes++;
 }
 return flashes;
}
static void runWorkerUntilIdle(){try{lightingTask(nullptr);assert(false);}catch(const LightingTaskStopped&){} }
static unsigned waitPhase=0;
static void disableAfterActiveWait(uint32_t timeout){
 if(waitPhase++==0){assert(timeout==5);assert(lightingSettingsSave(false,0));}
 else{assert(timeout==portMAX_DELAY);throw LightingTaskStopped{};}
}
static void activateAtIdleBoundary(uint32_t timeout){
 if(waitPhase==0){assert(timeout==portMAX_DELAY);++waitPhase;assert(lightingSettingsSave(true,0));assert(pendingNotifications>0);}
 else if(waitPhase==1){assert(timeout==5);++waitPhase;assert(lightingSettingsSave(false,0));}
 else{assert(timeout==portMAX_DELAY);throw LightingTaskStopped{};}
}
int main(){
 // Permission alone never forces a beam. Body bus only; push toggles inside AP.
 reset();assert(lightingSettingsSave(true,0));body();stalk(0);lightingService();assert(sent.empty());
 stalk(2,0,1);lightingService();assert(!lightingState.run.running&&sent.empty());
 stalk(2);assert(lightingState.run.running);lightingService();assert(sent.size()==1&&sent.back().can_id==0x3e9);
 assert(sent.back().bus==0&&sent.back().data[0]==0xf1&&(sent.back().data[1]&0x18)==0x10&&(sent.back().data[3]&1)==0);
 assert(sent.back().data[7]==teslaAdditiveChecksumPure(0x3e9,sent.back().data));
 // Car returns idle: a continuous-counter four-PUSH train, 10ms apart.
 now=230;fresh();stalk(0);body();dark();lightingService();
 int pushes=0;uint8_t prev=7;
 for(int i=0;i<4;i++){
  if(i){now+=10;fresh();lightingService();}
  const auto &f=sent.back();assert(f.can_id==0x249&&f.bus==0&&f.can_dlc==4);
  assert(((f.data[1]>>4)&3)==2&&(f.data[1]&15)==((prev+1)&15));prev=f.data[1]&15;
  assert(f.data[2]==0xb0&&f.data[3]==0x31&&f.data[0]==leftStalkChecksumPure(f.data,prev));pushes++;
  auto copy=f;lightingObserve(0,0x249,4,copy.data,3,now+1);assert(lightingState.run.running);
 }
 assert(pushes==4);
 // Second driver PUSH after echo guard stops ALL high-beam writes.
 now=1100;fresh();stalk(0);stalk(2);assert(!lightingState.run.running);auto n=sent.size();lightingService();assert(sent.size()==n);
 now+=600;fresh();stalk(0);stalk(2);assert(lightingState.run.running);gateAPActive=false;lightingService();assert(!lightingState.run.running);
 // Stale AP and missing timestamps close the gate.
 gateAPActive=true;lastDASStatusMillis=0;assert(!lightingApSnapshot(now));lastDASStatusMillis=100;now=4000;assert(!lightingApSnapshot(now));
 // Dynamic brake: only D, pedal, >8km/h; modifies no hazard/headlight bits.
 reset();assert(lightingSettingsSave(false,1));body();pedal(true,false);lightingService();assert(sent.size()==1);
 assert(sent.back().data[0]==0xf1&&sent.back().data[1]==0x09&&sent.back().data[3]==0xa1&&(sent.back().data[2]&0x40));
 now+=20;pedal(false,false);lightingService();assert((sent.back().data[2]&0x40)==0);
 n=sent.size();now+=20;nagCtx.vehicleSpeedRaw=600;pedal(true,false);lightingService();assert(sent.size()==n);
 now+=20;pedal(false,false);lightingService();nagCtx.vehicleSpeedRaw=601;pedal(true,false);lightingService();assert(sent.size()==n+1);
 // Invalid/stale brake data cannot hold the dynamic request indefinitely.
 now+=301;fresh();lightingService();assert(!lightingState.dynamic.requested&&(sent.back().data[2]&0x40)==0);
 reset();lightingSettingsSave(false,2);body();pedal(true,false);lightingService();assert(sent.empty());pedal(true,true);lightingService();assert(!sent.empty());
 // No output when passive, held, not ready, or after recovery epoch change.
 n=sent.size();passive=true;now+=20;lightingService();assert(sent.size()==n);passive=false;ready=false;lightingService();assert(sent.size()==n);ready=true;
 canTxBarrierState.epoch++;lightingService();assert(sent.size()==n&&!lightingState.body.valid);
 // Failed enqueue does not consume stalk train or counter; normal blinker wins.
 reset();lightingSettingsSave(true,0);body();stalk(2);now=230;fresh();stalk(0);dark();txSuccess=false;lightingService();assert(lightingState.train.left==4&&lightingState.stalk.counter==7);
 txSuccess=true;activeTurn=6;now+=10;lightingService();assert(sent.back().can_id==0x3e9);activeTurn=0;now+=10;lightingService();assert(sent.back().can_id==0x249);
 // Reject malformed frames and never arm the saved permission on stalkless profiles.
 reset();uint8_t bad[8]={};lightingObserve(0,0x249,3,bad,3,now);lightingObserve(0,0x249,4,bad,3,now);lightingObserve(0,0x3e9,8,bad,3,now);assert(!lightingState.stalk.valid&&!lightingState.body.valid);
 lightingSettingsSave(true,0);activeTurnSignalVariant=2;stalk(2);body();lightingService();assert(!lightingState.run.running&&sent.empty());activeTurnSignalVariant=1;
 // Persistent settings, failed saves and strict API validation.
 assert(lightingSettingsSave(true,2));lightingPermission=false;lightingBrakeMode=0;lightingSettingsLoad();assert(lightingPermission&&lightingBrakeMode==2);
 writeOk=false;assert(!lightingSettingsSave(false,0)&&lightingPermission&&lightingBrakeMode==2);writeOk=true;
 server.args={{"dynamicBrakeMode","junk"}};httpLightingUpdate();assert(server.status==400);
 server.args={{"apForcedHighBeam","0"}};httpLightingUpdate();assert(server.status==200&&!lightingPermission);
 activeTurnSignalVariant=2;server.args={{"apForcedHighBeam","1"}};httpLightingUpdate();assert(server.status==409&&!lightingPermission);
 httpLightingStats();assert(server.status==200);
 // Triple pull only, no output from permission or two pulls; 70ms halves.
 reset();lightingSettingsSave(false,0,true,false);rawStalk(0,0);lightingService();assert(sent.empty());
 armHigh();assert(lightingState.strobe.high.armed);lightingService();assert(sent.size()==1&&sent.back().can_id==0x249);
 assert((sent.back().data[1]&0x30)==0x10&&sent.back().data[2]==0xb0&&sent.back().data[3]==0x31);
 auto own=sent.back();lightingObserve(0,0x249,4,own.data,3,now+1);assert(lightingState.strobe.high.armed);
 now+=69;lightingService();assert((sent.back().data[1]&0x30)==0x10);
 now++;lightingService();assert((sent.back().data[1]&0x30)==0);
 now+=70;lightingService();assert((sent.back().data[1]&0x30)==0x10);
 // Source stays fresh; a fourth genuine pull beyond the cancel guard stops it.
 now+=600;rawStalk(0,12);now+=50;rawStalk(1,13);assert(!lightingState.strobe.high.armed);lightingService();assert((sent.back().data[1]&0x30)==0);
 // Switch OFF releases the injected PULL; ordinary blinkers keep priority.
 reset();lightingSettingsSave(false,0,true,false);armHigh();activeTurn=6;lightingService();assert(sent.empty());activeTurn=0;lightingService();assert(sent.size()==1);
 assert(lightingSettingsSave(false,0,false,false));now+=20;lightingService();assert((sent.back().data[1]&0x30)==0&&!lightingState.strobe.release);
 // Failed enqueue consumes neither level nor counter; retries are spaced.
 reset();lightingSettingsSave(false,0,true,false);armHigh();txSuccess=false;lightingService();n=sent.size();const uint8_t c=lightingState.stalk.counter;
 now+=5;lightingService();assert(sent.size()==n&&lightingState.stalk.counter==c);now+=15;txSuccess=true;lightingService();assert(sent.size()==n+1);
 assert(sent.back().data[0]==leftStalkChecksumPure(sent.back().data,sent.back().data[1]&15));
 // Rear fog: no auto-run on permission/held startup, MUX1 gesture only, 20 flashes.
 reset();lightingSettingsSave(false,0,false,true);fogTemplate();scroll(true);lightingService();assert(sent.empty());scroll(false);scroll(true,0);scroll(true,1,1);assert(lightingState.strobe.fogEdges==0);
 scroll(true);assert(lightingState.strobe.fogEdges==40);lightingService();assert(sent.size()==1);
 assert(sent.back().can_id==0x273&&sent.back().bus==0&&(sent.back().data[2]&0x80));
 for(int edge=1;edge<40;edge++){now+=100;fogTemplate();scroll(true);lightingService();assert(sent.size()==size_t(edge+1));}
 assert(lightingState.strobe.fogEdges==0&&!lightingState.strobe.fogOn);
 for(auto &f:sent){assert(f.can_id==0x273&&f.data[0]==0x54&&f.data[1]==0x23&&(f.data[2]&0x7f)==0x11&&f.data[7]==0xdc);}
 n=sent.size();now+=100;scroll(true);lightingService();assert(sent.size()==n);scroll(false);scroll(true);assert(lightingState.strobe.fogEdges==40);
 // OFF sends one final dark level. Bad templates and transport holds never send.
 lightingService();assert(lightingState.strobe.fogOn);lightingSettingsSave(false,0);now+=100;lightingService();assert(!lightingState.strobe.fogOn&&!lightingState.strobe.fogRelease);
 reset();lightingSettingsSave(false,0,true,true);armHigh();passive=true;lightingService();assert(sent.empty()&&!lightingState.strobe.high.armed);passive=false;
 lightingSettingsSave(false,0,true,true);armHigh();canTxBarrierState.epoch++;lightingService();assert(sent.empty());
 // Persist both permissions without restoring any run or gesture state.
 reset();assert(lightingSettingsSave(true,2,true,true));lightingPermission=lightingHighStrobePermission=lightingRearFogPermission=false;lightingBrakeMode=0;lightingSettingsLoad();
 assert(lightingPermission&&lightingBrakeMode==2&&lightingHighStrobePermission&&lightingRearFogPermission&&!lightingState.strobe.high.armed);
 server.args={{"rearFogStrobe","bad"}};httpLightingUpdate();assert(server.status==400);
 server.args={{"rearFogStrobe","0"}};httpLightingUpdate();assert(server.status==200&&!lightingRearFogPermission&&lightingHighStrobePermission);
 activeTurnSignalVariant=2;server.args={{"highBeamStrobe","1"}};httpLightingUpdate();assert(server.status==409);
 server.args={{"highBeamStrobe","0"}};httpLightingUpdate();assert(server.status==200&&!lightingHighStrobePermission);
 // 10 Hz SCCM frames with a free-running counter keep the train alive (it
 // used to stop after six flashes); TX never takes the SCCM's next counters.
 reset();lightingSettingsSave(false,0,true,false);armHigh();sccmCounter=6;
 assert(strobeDrive(3000,0)>=20&&lightingState.strobe.high.armed);
 // Our own frames echoed back never cancel the train or refresh the template.
 {const uint32_t seen=lightingState.stalk.ms;for(int i=0;i<40;i++){now++;auto own=sent.back();lightingObserve(0,0x249,4,own.data,3,now);}
  assert(lightingState.stalk.ms==seen&&lightingState.strobe.high.armed);}
 strobeDrive(500,0);assert(lightingState.strobe.high.armed);
 // A genuine PULL on the SCCM's next counter stops the train even when its
 // bytes equal a strobe frame still inside the echo window.
 {reset();lightingSettingsSave(false,0,true,false);armHigh();sccmCounter=6;strobeDrive(1000,0);
  uint8_t pull[4]={0,uint8_t(0xd0u|sccmCounter),0xb0,0x31};pull[0]=leftStalkChecksumPure(pull,sccmCounter);
  auto &e=lightingState.strobe;memcpy(e.echo[e.echoNext],pull,4);e.echoMs[e.echoNext]=now;e.echoNext=(e.echoNext+1)%8;if(e.echoCount<8)e.echoCount++;
  now++;lightingObserve(0,0x249,4,pull,3,now);assert(!lightingState.strobe.high.armed);}
 reset();lightingSettingsSave(false,0,true,false);armHigh();sccmCounter=6;strobeDrive(1500,0);
 // A single genuine pull stops it, and an immediate triple pull re-arms it.
 strobeDrive(200,1);assert(!lightingState.strobe.high.armed);strobeDrive(300,0);
 for(int i=0;i<3;i++){strobeDrive(100,1);strobeDrive(200,0);}
 assert(lightingState.strobe.high.armed&&strobeDrive(1500,0)>=10);
 // A silent stalk pauses TX after 300 ms and stops the train after 1 s.
 {const uint32_t quiet=now;size_t before=sent.size();uint32_t lastTx=0;
  for(uint32_t t=0;t<1200;t+=5){now+=5;lightingService();if(sent.size()!=before){before=sent.size();lastTx=now;}}
  assert(lastTx<=quiet+305&&!lightingState.strobe.high.armed);}


 // T2CAN physical routing: Body+Chassis -> A; YL -> B. No S/X or Party+Chassis TX.
 for(uint8_t profile : {uint8_t(1),uint8_t(2),uint8_t(6)}){
  reset();activeVehicleProfile=profile;activeVehicleTopology=profile==2?2:1;
  assert(lightingBodyBus()==(profile==1?2:profile==2?1:0));
  lightingSettingsSave(true,0);body();stalk(0);stalk(2);lightingService();
  if(profile==6){assert(sent.empty());server.args={{"rearFogStrobe","1"}};httpLightingUpdate();assert(server.status==409);}
  else{assert(sent.size()==1&&sent.back().bus==(profile==1?1:0));}
 }
 reset();activeVehicleTopology=3;lightingSettingsSave(false,2,true,true);body();pedal(true,true);armHigh();fogTemplate();scroll(false);scroll(true);lightingService();assert(sent.empty());
 // Freshness, both-controller readiness, maintenance and YL Summon priority.
 reset();lightingSettingsSave(true,0);body();stalk(0);stalk(2);barrierOpen=false;lightingService();assert(sent.empty());
 reset();lightingSettingsSave(true,0);body();stalk(0);stalk(2);twaiReady=false;lightingService();assert(sent.empty());
 reset();lightingSettingsSave(true,0);body();stalk(0);stalk(2);canTxAdministrativeHold=true;lightingService();assert(sent.empty());
 reset();activeVehicleProfile=1;activeVehicleTopology=1;lightingSettingsSave(true,0);body();stalk(0);stalk(2);admission=false;lightingService();assert(sent.empty());
 // Physical RX normalization: BODY B and brake CHASSIS/PARTY A on YL.
 reset();activeVehicleProfile=1;activeVehicleTopology=1;
 uint8_t templateBody[8]={};templateBody[7]=teslaAdditiveChecksumPure(0x3e9,templateBody);
 lightingObservePhysical(0,0x3e9,8,templateBody,3,now);assert(!lightingState.body.valid);
 lightingObservePhysical(1,0x3e9,8,templateBody,3,now);assert(lightingState.body.valid);
 uint8_t templateBrake[8]={0,0,2,81,0,0,0,0};
 lightingObservePhysical(1,0x39d,5,templateBrake,3,now);assert(!lightingState.brakeSeen[1]);
 lightingObservePhysical(0,0x39d,5,templateBrake,3,now);assert(lightingState.brakeSeen[1]);
 lightingTaskReady=false;server.args={{"rearFogStrobe","1"}};httpLightingUpdate();assert(server.status==503);
 // Persistence failures do not change the live permission snapshot.
 reset();lightingSettingsSave(false,0);writeOk=false;assert(!lightingSettingsSave(true,2,true,true));assert(!lightingPermission&&lightingBrakeMode==0&&!lightingHighStrobePermission&&!lightingRearFogPermission);writeOk=true;
 // Fully OFF: no periodic task wake and no shared CAN TX barrier acquisition.
 reset();for(unsigned i=0;i<100;++i){now+=5;lightingService();}
 assert(barrierTakes==0&&sent.empty());runWorkerUntilIdle();
 assert(workerWaits==std::vector<uint32_t>({portMAX_DELAY}));
 // Each permission independently keeps the original 5 ms active cadence.
 for(unsigned option=0;option<5;++option){
  reset();assert(lightingSettingsSave(option==0,option==1?1:option==2?2:0,option==3,option==4));
  waitPhase=0;workerWaitHook=disableAfterActiveWait;runWorkerUntilIdle();
  assert(workerWaits==std::vector<uint32_t>({5,portMAX_DELAY}));
 }
 // Activation racing with the idle wait is retained as a notification.
 reset();waitPhase=0;workerWaitHook=activateAtIdleBoundary;runWorkerUntilIdle();
 assert(workerWaits==std::vector<uint32_t>({portMAX_DELAY,5,portMAX_DELAY}));
 assert(notificationCount==2&&!lightingWorkerHasWork());
 // Failed save cannot change permission or wake a sleeping worker.
 reset();lightingWorkerHandle=currentWorker;writeOk=false;
 assert(!lightingSettingsSave(true,0)&&!lightingPermission&&notificationCount==0);
 writeOk=true;runWorkerUntilIdle();assert(workerWaits==std::vector<uint32_t>({portMAX_DELAY}));
 // Persisted enabled settings are observed when the worker first starts.
 reset();savedConfig=0x101u;lightingSettingsLoad();assert(lightingPermission);
 waitPhase=0;workerWaitHook=disableAfterActiveWait;runWorkerUntilIdle();
 assert(workerWaits==std::vector<uint32_t>({5,portMAX_DELAY}));
 // OFF still releases a previously asserted strobe level before sleeping.
 reset();assert(lightingSettingsSave(false,0,true,false));armHigh();lightingService();
 assert(lightingState.strobe.highLevel);assert(lightingSettingsSave(false,0));
 assert(lightingWorkerHasWork());now+=20;lightingService();
 assert(!lightingState.strobe.release&&!lightingWorkerHasWork());
 // Silent/blocked CAN cannot leave the OFF worker polling indefinitely.
 for(uint32_t start:{100u,UINT32_MAX-100u}){
  reset();now=start;lightingState.dynSent=true;
  assert(lightingSettingsSave(false,0));assert(lightingWorkerHasWork());
  now+=999;assert(lightingWorkerHasWork());now+=1;
  const auto before=barrierTakes;lightingService();assert(!lightingWorkerHasWork());
  assert(barrierTakes==before&&!lightingState.dynSent);
 }
 puts("PASS Lighting idle worker: OFF blocks indefinitely, ON wakes without races, all permissions, save failure, persisted ON and bounded final release");

}
