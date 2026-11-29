"""Host checks for radio boot ordering, real capture allocation and BLE init failures. No firmware build."""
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
cap=(root/'driver_monitor_capture.h').read_text(encoding='utf8');ble=(root/'s3xy_ble.h').read_text(encoding='utf8');web=(root/'web_api.h').read_text(encoding='utf8');ino=next(root.glob('*.ino')).read_text(encoding='utf8')
assert 'driverMonitorCaptureInit(false);' in ino
assert 'FlashSize=16M,PSRAM=opi,PartitionScheme=' in (root/'Compile-T2CAN-Variants.ps1').read_text(encoding='utf-8-sig')
assert 'if (!driverMonitorCaptureInit()) return false;' in cap # explicit capture keeps the old allocation path
assert web.index('s3xyWifiSetReady();',web.index('static void webTask('))>web.index('server.begin();',web.index('static void webTask('))
init=block(ble,'static bool s3xyMapperInit() {');init=init[:init.index('#if S3XY_DIAGNOSTICS_ENABLED')]+'++securityConfigured;return true;\n}'
mapper=ble[ble.index('static void s3xyMapperTask(void *arg) {'):]
mapper=mapper[:mapper.index('    S3xyCommandRequest cmd = {};')]+'''    ++commandsConsumed;
    if(s3xyBluetoothMasterIsEnabled()&&!s3xyBleInitialized)++bleInitCalls;
    return;
  }
}'''
cpp=r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <string>
#define T2CAN_SERIAL_PRINTF(...) ((void)0)
using portMUX_TYPE=int;
static int driverMonitorCaptureMux=0,s3xyMux=0;
static void portENTER_CRITICAL(int*){}static void portEXIT_CRITICAL(int*){}
constexpr unsigned DRIVER_MONITOR_PRE_CAPACITY=512,DRIVER_MONITOR_ARCHIVE_CAPACITY=2048,DRIVER_MONITOR_MAX_SEGMENTS=12,DRIVER_MONITOR_LABEL_NONE=255;
constexpr int MALLOC_CAP_SPIRAM=1,MALLOC_CAP_8BIT=2,MALLOC_CAP_INTERNAL=4,MALLOC_CAP_DMA=8,S3XY_LOG_ERROR=1;
static bool psramAvailable=false;static unsigned psramAttempts=0,internalAttempts=0;
static unsigned partialFailure=0;static std::map<void*,size_t> allocations;
static void *allocate(size_t n){void*p=std::malloc(n);if(p)allocations[p]=n;return p;}
static void *heap_caps_malloc(size_t n,int caps){assert(caps==(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));++psramAttempts;if(!psramAvailable||(partialFailure&&psramAttempts==partialFailure))return nullptr;return allocate(n);}
static void *internalAlloc(size_t n){++internalAttempts;return allocate(n);}
static void release(void*p){if(p){assert(allocations.erase(p)==1);std::free(p);}}
'''
for name in ['DriverMonitorSample','DriverMonitorRecord','DriverMonitorSegment']:cpp+=block(cap,'struct '+name+' {')+';\n'
cpp+=r'''
static DriverMonitorSample *driverMonitorPreRing=nullptr;static DriverMonitorRecord *driverMonitorArchive=nullptr;
static DriverMonitorSegment driverMonitorSegments[DRIVER_MONITOR_MAX_SEGMENTS]={};
static bool driverMonitorUsingPsram=false,driverMonitorInitError=false,driverMonitorCapturing=false,driverMonitorExporting=false;
static unsigned driverMonitorPreHead=0,driverMonitorPreCount=0,driverMonitorArchiveCount=0,driverMonitorSegmentCount=0,driverMonitorCurrentSegment=0,driverMonitorCurrentLabel=0;
static uint32_t driverMonitorTriggerMs=0,driverMonitorPostDeadlineMs=0;
#define malloc internalAlloc
#define free release
'''
cpp+=block(cap,'static void driverMonitorFreeBuffers() {')+'\n'+block(cap,'static bool driverMonitorCaptureInit(')+'\n#undef malloc\n#undef free\n'
cpp+=r'''
static bool master=true,stopRequested=false,s3xyBleInitialized=false,s3xyWifiReady=false;
static unsigned delays=0,commandsConsumed=0,bleInitCalls=0,shutdowns=0,deleted=0,securityConfigured=0,logs=0;
static char s3xyDiscoveryError[64]={};
static bool s3xyBluetoothMasterIsEnabled(){return master;}
static bool s3xyRuntimeStopIsPending(){return stopRequested;}
static void s3xyRuntimeShutdown(){++shutdowns;}
static void vTaskDelete(void*){++deleted;}
#define pdMS_TO_TICKS(x) (x)
'''
cpp+=block(ble,'static void s3xyWifiSetReady()')+'\n'+block(ble,'static bool s3xyWifiIsReady()')+'\n'
cpp+=r'''
static void vTaskDelay(unsigned ms){assert(ms==50&&!commandsConsumed&&!bleInitCalls);if(++delays==2)s3xyWifiSetReady();}
static void s3xyLogPush(int,const char*){++logs;}
struct BLEDevice{static bool initialized,nextResult;static void init(const char*){++bleInitCalls;initialized=nextResult;}static bool getInitialized(){return initialized;}};
bool BLEDevice::initialized=false;bool BLEDevice::nextResult=false;
'''
cpp+=r'''
static uint32_t millis(){return 100;}
static size_t heap_caps_get_total_size(int caps){assert(caps==MALLOC_CAP_SPIRAM);return psramAvailable?8388608u:0u;}
static size_t heap_caps_get_free_size(int caps){if(caps==MALLOC_CAP_SPIRAM)return psramAvailable?8000000u:0u;return caps==(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)?50000u:24000u;}
static size_t heap_caps_get_largest_free_block(int caps){assert(caps==(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));return 12000u;}
static std::string serialOutput;
struct FakeSerial{template<typename...Args>int printf(const char*fmt,Args...args){char out[256];int n=std::snprintf(out,sizeof(out),fmt,args...);assert(n>0&&unsigned(n)<sizeof(out));serialOutput+=out;return n;}}Serial;
static constexpr const char*S3XY_RADIO_DIAGNOSTIC="T2-RADIO-DIAG2";
'''
cpp+=block(ble,'struct S3xyRadioDiagnostic {')+';\nstatic S3xyRadioDiagnostic s3xyRadioDiagnostic;\n'
cpp+=block(ble,'static S3xyRadioDiagnostic s3xyRadioSnapshot()')+'\n'+block(ble,'static void s3xyRadioTrace(')+'\n'
cpp+=init+'\n'+mapper+r'''
int main(){
 static_assert(sizeof(DriverMonitorSample)*DRIVER_MONITOR_PRE_CAPACITY+sizeof(DriverMonitorRecord)*DRIVER_MONITOR_ARCHIVE_CAPACITY==57344,"capture reserve");
 // No PSRAM at boot must leave every internal radio byte available.
 assert(!driverMonitorCaptureInit(false)&&internalAttempts==0&&allocations.empty());
 // Partial PSRAM allocation failure is freed without a boot fallback.
 psramAvailable=true;psramAttempts=0;partialFailure=2;
 assert(!driverMonitorCaptureInit(false)&&internalAttempts==0&&allocations.empty());
 // PSRAM capture and repeated initialization preserve the existing behavior.
 partialFailure=0;assert(driverMonitorCaptureInit(false)&&driverMonitorUsingPsram&&!driverMonitorInitError);
 assert(allocations.size()==2&&internalAttempts==0);const auto attempts=psramAttempts;
 assert(driverMonitorCaptureInit(false)&&psramAttempts==attempts);driverMonitorFreeBuffers();assert(allocations.empty());
 // Explicit capture may still use its historical internal fallback.
 psramAvailable=false;assert(driverMonitorCaptureInit()&&!driverMonitorUsingPsram&&internalAttempts==2);
 size_t bytes=0;for(const auto &entry:allocations)bytes+=entry.second;assert(bytes==57344);
 driverMonitorFreeBuffers();assert(allocations.empty());
 // Saved Bluetooth ON waits for Wi-Fi/web before taking commands or initializing BLE.
 s3xyMapperTask(nullptr);assert(delays==2&&commandsConsumed==1&&bleInitCalls==1&&s3xyWifiIsReady());
 // OFF/shutdown remains serviceable while Wi-Fi is not ready.
 s3xyWifiReady=false;stopRequested=true;commandsConsumed=bleInitCalls=0;
 s3xyMapperTask(nullptr);assert(shutdowns==1&&deleted==1&&!commandsConsumed&&!bleInitCalls);
 stopRequested=false;master=false;s3xyMapperTask(nullptr);assert(!bleInitCalls);
 // An already initialized connection is not held up by the startup fence.
 master=true;s3xyBleInitialized=true;const auto before=delays;s3xyMapperTask(nullptr);assert(delays==before&&!bleInitCalls);
 // A failed library init must not touch security or scanner setup.
 BLEDevice::nextResult=false;assert(!s3xyMapperInit()&&securityConfigured==0&&logs==1&&s3xyDiscoveryError[0]);
 assert(std::string(s3xyRadioSnapshot().stage)=="ble-init-returned");
 assert(serialOutput.find("@RADIO,T2-RADIO-DIAG2,ble-init-begin,internal=50000,largest=12000,dma=24000,psram=0,psramFree=0,ms=100")!=std::string::npos);
 assert(s3xyRadioSnapshot().internalFree==50000&&s3xyRadioSnapshot().internalLargest==12000&&s3xyRadioSnapshot().dmaFree==24000);
 psramAvailable=true; BLEDevice::nextResult=true;assert(s3xyMapperInit()&&securityConfigured==1);
 assert(s3xyRadioSnapshot().psramTotal==8388608u&&s3xyRadioSnapshot().psramFree==8000000u);
 assert(serialOutput.find("psram=8388608,psramFree=8000000")!=std::string::npos);
 master=false;const auto count=bleInitCalls;assert(!s3xyMapperInit()&&bleInitCalls==count);
 puts("PASS radio startup: 56 KiB boot reserve, PSRAM success/partial failure, explicit capture fallback, Wi-Fi-before-BLE, stop handling and failed BLE init guard");
}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'radio.cpp').write_text(cpp)
 subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-variable','-Wno-unused-function',str(p/'radio.cpp'),'-o',str(p/'radio')],check=True)
 subprocess.run([str(p/'radio')],check=True)
