#include <cassert>
#include <cstdint>
#include <cstring>
using std::memcpy;
struct twai_message_t { uint32_t identifier=0; unsigned extd=0,rtr=0,data_length_code=0; uint8_t data[8]={}; };
using esp_err_t=int;
constexpr int ESP_OK=0, ESP_FAIL=-1, pdTRUE=1, portMAX_DELAY=1, CAN_TX_FRESH_VH=2;
constexpr int VEHICLE_MODEL_Y_LEGACY=3, VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS=2;
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)(x))
#define portEXIT_CRITICAL(x) ((void)(x))
int mutex=1; int *canTxBarrierMutex=&mutex;
int activeVehicleProfile=3, activeVehicleTopology=2;
bool vehicleProfileSetupMode=false,vehicleProfileNvsError=false,hold=false,admit=true;
uint32_t now=0; int sent=0; twai_message_t last;
uint32_t millis(){return now;}
int xSemaphoreTake(int *,int){return pdTRUE;}
void xSemaphoreGive(int *){}
bool canUsbTxHeld(){return hold;}
bool twaiNonSummonAdmissionOpen(){return admit;}
uint32_t canTxEpochSnapshot(){return 1;}
esp_err_t canTxTwaiTransmitValidated(twai_message_t *f,uint32_t,int,bool (*v)(twai_message_t*,void*),void *p){
  if(!v(f,p))return ESP_FAIL; last=*f; ++sent; return ESP_OK;
}
#include "summon_range_runtime.h"
int main(){
  twai_message_t car={},stock={};car.identifier=0x309;stock.identifier=0x3db;
  car.data_length_code=stock.data_length_code=8; memset(car.data,0xaa,8);memset(stock.data,0x55,8);
  now=100;assert(summonRangeSetEnabled(true));summonRangeObserve(car,now);summonRangeObserve(stock,now);
  assert(sent==1);assert(last.data[0]==0xaa && last.data[7]==0x54);
  now=399;summonRangeTick();assert(sent==1);now=400;summonRangeTick();assert(sent==2);
  now=500;summonRangeTick();assert(sent==3);now=600;summonRangeTick();assert(sent==4);
  now=700;summonRangeTick();assert(sent==4);
  now=800;summonRangeObserve(stock,now);assert(sent==5);
  now=3101;summonRangeObserve(stock,now);assert(sent==5);
  now=3200;summonRangeObserve(car,now);hold=true;summonRangeObserve(stock,now);assert(sent==5);hold=false;
  now=3300;admit=false;summonRangeObserve(stock,now);assert(sent==5);admit=true;
  assert(summonRangeSetEnabled(false));now=3400;summonRangeObserve(stock,now);assert(sent==5);
  assert(summonRangeSetEnabled(true));summonRangeObserve(car,now);summonRangeObserve(stock,now);assert(sent==6);
  summonRangeResetLocked();now=3500;summonRangeTick();assert(sent==6);
  activeVehicleProfile=1;assert(!summonRangeSetEnabled(true));
}
