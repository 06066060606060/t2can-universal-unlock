"""Production Park/Summon admission, queued TX cancellation, persistence and HTTP; no firmware build."""
from pathlib import Path
import os,re,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
web=(root/'web_api.h').read_text(encoding='utf8')
def fn(sig):
 a=web.index(sig);return web[a:web.index('\n}',a)+2]
code=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <map>
#include <string>
#include <initializer_list>
#include "summon_state_pure.h"
using TickType_t=int;using esp_err_t=int;using portMUX_TYPE=int;
constexpr int ESP_OK=0,ESP_FAIL=-1,ESP_ERR_INVALID_ARG=-2,ESP_ERR_INVALID_STATE=-3,pdTRUE=1,portMUX_INITIALIZER_UNLOCKED=0;
constexpr uint32_t CAN_EFF_MASK=0x1fffffff,CAN_EFF_FLAG=0x80000000,CAN_RTR_FLAG=0x40000000,CAN_ERR_FLAG=0x20000000;
#define pdMS_TO_TICKS(x) (x)
int canTxBarrierMutex=1;bool held=false,busy=false,canTxAdministrativeHold=false,twaiReady=true,mcpReady=true;
void portENTER_CRITICAL(int*){}void portEXIT_CRITICAL(int*){}
int xSemaphoreTake(int,int){if(held||busy)return 0;held=true;return pdTRUE;}void xSemaphoreGive(int){assert(held);held=false;}
struct can_frame{uint32_t can_id;uint8_t can_dlc,data[8];};
struct twai_message_t{uint32_t identifier;uint8_t data_length_code;bool extd,rtr;uint8_t data[8];};
struct MCP2515{enum ERROR{ERROR_OK,ERROR_FAIL};};
int nativeA=0,nativeB=0,pendingA=0,pendingB=0,purgesA=0,purgesB=0;bool abortFail=false,queueFail=false;
void (*abortHook)()=nullptr;
struct {MCP2515::ERROR sendMessage(const can_frame*){++nativeA;++pendingA;return MCP2515::ERROR_OK;}MCP2515::ERROR abortPendingTransmissions(){assert(held);++purgesA;if(abortHook){auto h=abortHook;abortHook=nullptr;h();}if(abortFail)return MCP2515::ERROR_FAIL;pendingA=0;return MCP2515::ERROR_OK;}}Can_A;
int twai_transmit(const twai_message_t*,int){++nativeB;++pendingB;return ESP_OK;}
int twai_clear_transmit_queue(){assert(held);++purgesB;if(queueFail)return ESP_FAIL;pendingB=0;return ESP_OK;}
uint8_t profile=3;bool activeProfileTlsscRestoreSupported(){return profile>=1&&profile<=6;}bool activeProfileUsesYlTopology(){return profile==1||profile==6;}
std::map<std::string,bool> nvs;bool writeOk=true,openOk=true;
struct Preferences{bool begin(const char*ns,bool){assert(strcmp(ns,"r79")==0);return openOk;}bool getBool(const char*k,bool d){return nvs.count(k)?nvs[k]:d;}size_t putBool(const char*k,bool v){if(!writeOk)return 0;nvs[k]=v;return sizeof(bool);}void end(){}};
#include "park_tx_block.h"
struct String:std::string{using std::string::string;};
std::map<std::string,bool> fields;
struct JsonWriterArduino{JsonWriterArduino(String&){fields.clear();}void boolean(const char*k,bool v){fields[k]=v;}void finish(){}};
struct {std::map<std::string,String>argsMap;int status=0;int args(){return argsMap.size();}String arg(const char*k){return argsMap[k];}void send(int c,const char*,const String&){status=c;}}server;
bool httpBoolArg(const char*k,bool&v){if(!server.argsMap.count(k))return false;const auto t=server.arg(k);if(t!="0"&&t!="1")return false;v=t=="1";return true;}
'''+fn('static void httpParkTxBlockStats(){')+'\n'+fn('static void httpParkTxBlockUpdate(){')+r'''
static void newBlockDuringAbort(){parkTxObserve(false,false);parkTxObserve(true,false);}
static void reset(){parkTxSetEnabled(false);parkTxObserve(false,false);abortFail=queueFail=false;parkTxService();nativeA=nativeB=pendingA=pendingB=purgesA=purgesB=0;}
int main(){
 parkTxLoad();assert(!parkTxIsEnabled()&&!parkTxIsBlocked());
 for(bool enabled:{false,true})for(bool park:{false,true})for(bool summon:{false,true}){
  reset();parkTxObserve(park,summon);parkTxSetEnabled(enabled);bool expected=enabled&&(park||summon);assert(parkTxIsBlocked()==expected);
  parkTxService();assert(!parkTxPurgePending);
  can_frame a={0x370,8,{}};twai_message_t b={0x3fd,8,false,false,{1}};
  const int na=nativeA,nb=nativeB;
  assert((parkTxMcpSend(&a)==MCP2515::ERROR_OK)==!expected);assert((parkTxTwaiTransmit(&b,0)==ESP_OK)==!expected);
  assert(nativeA==na+!expected&&nativeB==nb+!expected);
 }
 // All profiles/buses: Restore needs its dedicated source, exact route and valid stock patch.
 for(profile=1;profile<=6;++profile){
  reset();parkTxObserve(true,true);assert(parkTxSave(true));assert(parkTxIsBlocked());
  uint8_t expectedBus=activeProfileUsesYlTopology()?1:2;
  for(uint8_t dlc:{6,8}){
   can_frame a={0x331,dlc,{0xdb,1,2,3,4,5,6,7}};twai_message_t b={0x331,dlc,false,false,{0xdb,1,2,3,4,5,6,7}};
   assert(parkTxMcpSend(&a)!=MCP2515::ERROR_OK&&parkTxTwaiTransmit(&b,0)!=ESP_OK);
   assert((parkTxMcpSend(&a,true)==MCP2515::ERROR_OK)==(expectedBus==1));assert((parkTxTwaiTransmit(&b,0,true)==ESP_OK)==(expectedBus==2));
   for(int bad=0;bad<6;++bad){auto x=a;auto y=b;
    if(bad==0){x.can_id=0x3ee;y.identifier=0x3ee;}if(bad==1){x.can_dlc=7;y.data_length_code=7;}
    if(bad==2){x.can_id|=CAN_EFF_FLAG;y.extd=true;}if(bad==3){x.can_id|=CAN_RTR_FLAG;y.rtr=true;}
    if(bad==4){x.data[0]=0;y.data[0]=0;}if(bad==5){x.can_id|=CAN_ERR_FLAG;y.identifier=0x333;}
    assert(parkTxMcpSend(&x,true)!=MCP2515::ERROR_OK&&parkTxTwaiTransmit(&y,0,true)!=ESP_OK);
   }
  }
 }
 // Known P stays blocked on invalid/stale gear; only a real non-P observation releases it.
 reset();parkTxSetEnabled(true);SummonConfirmedGearLatchPure latch={};
 SummonGearDecisionPure gear={};gear.valid=true;gear.parked=true;gear.source=SUMMON_GEAR_118;gear.observedMs=100;
 summonGearLatchApplyDecisionPure(latch,gear);parkTxObserve(latch.state==SUMMON_CONFIRMED_GEAR_PARK,false);assert(parkTxIsBlocked());
 gear.valid=false;gear.parked=false;summonGearLatchApplyDecisionPure(latch,gear);parkTxObserve(latch.state==SUMMON_CONFIRMED_GEAR_PARK,false);assert(parkTxIsBlocked());
 gear.valid=true;summonGearLatchApplyDecisionPure(latch,gear);parkTxObserve(latch.state==SUMMON_CONFIRMED_GEAR_PARK,false);assert(!parkTxIsBlocked());parkTxService();
 // Standard hardware: purge the TWAI software queue and reject all new enqueues.
 reset();pendingA=3;pendingB=6;parkTxSetEnabled(true);parkTxObserve(true,false);assert(parkTxPurgePending);
 can_frame a={0x331,8,{0x1b}};twai_message_t b={0x331,8,false,false,{0x1b}};
 assert(parkTxMcpSend(&a,true)!=MCP2515::ERROR_OK&&parkTxTwaiTransmit(&b,0,true)!=ESP_OK);
 busy=true;parkTxService();assert(parkTxPurgePending&&pendingA==3&&pendingB==6);busy=false;
 queueFail=true;parkTxService();assert(parkTxPurgePending);queueFail=false;
 canTxAdministrativeHold=true;const int pa=purgesA;parkTxService();assert(parkTxPurgePending&&purgesA==pa);canTxAdministrativeHold=false;
 parkTxService();assert(!parkTxPurgePending&&pendingB==0&&purgesA==0);
 parkTxObserve(false,false);assert(!parkTxIsBlocked());assert(parkTxMcpSend(&a)==MCP2515::ERROR_OK&&parkTxTwaiTransmit(&b,0)==ESP_OK);
 // Actual HTTP handler: strict bool, one field, save failure/busy preservation and load.
 reset();server.argsMap={{"enabled","1"}};httpParkTxBlockUpdate();assert(server.status==200&&parkTxIsEnabled());
 parkTxSetEnabled(false);parkTxLoad();assert(parkTxIsEnabled());
 for(const char*v:{"","true","2","-1","01"}){server.argsMap={{"enabled",v}};httpParkTxBlockUpdate();assert(server.status==400&&parkTxIsEnabled());}
 server.argsMap={{"enabled","0"},{"extra","1"}};httpParkTxBlockUpdate();assert(server.status==400);
 server.argsMap={{"enabled","0"}};writeOk=false;httpParkTxBlockUpdate();assert(server.status==503&&parkTxIsEnabled());writeOk=true;
 busy=true;httpParkTxBlockUpdate();assert(server.status==503&&parkTxIsEnabled());busy=false;
 httpParkTxBlockUpdate();assert(server.status==200&&!parkTxIsEnabled());
 puts("PASS real Park TX boundary: P OR Summon, all profiles/buses, only tagged Restore exception, latched gear, TWAI queue purge, failures, persistence and HTTP");
}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'park.cpp').write_text(code,encoding='utf8')
 subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-function','-fsanitize=address,undefined','-I',str(root),str(p/'park.cpp'),'-o',str(p/'park')],check=True)
 subprocess.run([str(p/'park')],check=True)
# Guard every physical enqueue: no direct feature path may evade the common boundary.
for p in list(root.glob('*.h'))+list((root/'lighting').glob('*.h')):
 if p.name=='park_tx_block.h':continue
 s=p.read_text(encoding='utf8')
 assert not re.search(r'\btwai_transmit\s*\(|Can_A\.sendMessage\s*\(',s),p
logic=(root/'vehicle_logic.h').read_text(encoding='utf8');assert 'parkTxObserve(summonConfirmedGearLatch.state==SUMMON_CONFIRMED_GEAR_PARK,gateSummoning);' in logic
runtime=(root/'can_runtime.h').read_text(encoding='utf8');assert runtime.count('parkTxService();')==2
restore=(root/'tlssc_restore.h').read_text(encoding='utf8');assert 'parkTxMcpSend(&out,true)' in restore and 'parkTxTwaiTransmit(&frame,0,true)' in restore
print('PASS static production wiring: every raw send guarded, gear/Summon latch hook, both RX owners purge, only Restore tags its exception')
