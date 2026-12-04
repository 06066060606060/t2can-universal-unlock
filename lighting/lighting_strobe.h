#pragma once
// Small adapter for the user-supplied triple-PULL and scroll-wheel gestures.
// Called only while lightingSettingsMux is held; TX uses the existing barrier.
struct LightingStrobeRuntime {
  LightingHs2Pure high={};
  LightingHsTriplePullPure gesture={};
  LightingTemplate fog;
  bool seenStalk=false, release=false, highSent=false, highLevel=false;
  uint8_t prevDir=0, fogEdges=0, carCounter=0;
  bool carCounterValid=false;
  bool fogHeld=true, fogKnown=false, fogOn=false, fogRelease=false;
  bool highAttempted=false, fogAttempted=false, highAttemptLevel=false;
  uint32_t highAttemptMs=0, fogAttemptMs=0, fogStallMs=0;
  uint8_t echo[8][4]={}, echoCount=0, echoNext=0;
  uint32_t echoMs[8]={};
};
static bool lightingHighStrobePermission=false,lightingRearFogPermission=false;
static bool lightingStrobeOwns249(const LightingStrobeRuntime &s){return s.high.armed||s.release;}
// Template age limits for the strobe. A stale template only pauses TX; the
// train is stopped only once the stalk has been silent for much longer.
static constexpr uint32_t LIGHTING_STROBE_TEMPLATE_FRESH_MS=300u;
static constexpr uint32_t LIGHTING_STROBE_TEMPLATE_STOP_MS=1000u;
// Our 50 Hz counter keeps landing on the counter of the SCCM's own 10-20 Hz
// frame, so a byte compare alone swallowed genuine car frames: idle ones
// starved the template and stopped the train after ~800 ms (six flashes), and
// PULLs went missing. The SCCM counter advances by one per frame. Strobe TX
// never uses the next three values, so the next two (one lost frame) always
// mean the car, even when a car frame lands between our TX and its echo.
static bool lightingStrobeCarCounterAhead(const LightingStrobeRuntime &s,uint8_t counter,uint8_t span){
  return s.carCounterValid&&uint8_t((counter-s.carCounter-1u)&15u)<span;
}
static bool lightingStrobeEcho249(const LightingStrobeRuntime &s,const uint8_t *data,uint32_t now){
  if(lightingStrobeCarCounterAhead(s,data[1]&15u,2u))return false;
  for(uint8_t i=0;i<s.echoCount;i++)if(uint32_t(now-s.echoMs[i])<=200u&&memcmp(data,s.echo[i],4)==0)return true;
  return false;
}
static void lightingStrobeStopHigh(LightingStrobeRuntime &s){
  if(s.highSent&&s.highLevel)s.release=true;
  lightingHs2DisarmPure(s.high);lightingHsTriplePullResetPure(s.gesture);
}
static void lightingStrobeConfigure(LightingStrobeRuntime &s,bool high,bool fog){
  if(!high)lightingStrobeStopHigh(s);
  if(!fog){s.fogEdges=0;s.fogRelease=s.fogOn;s.fogKnown=false;s.fogHeld=true;}
}
static void lightingStrobeObserve249(LightingStrobeRuntime &s,const uint8_t *data,uint32_t ms,bool authorized){
  const uint8_t dir=(data[1]>>4)&3u;
  const bool edge=s.seenStalk&&dir==1u&&s.prevDir!=1u;
  s.carCounter=data[1]&15u;s.carCounterValid=true;  // the caller already dropped our echoes
  s.seenStalk=true;s.prevDir=dir;
  if(!authorized){lightingStrobeStopHigh(s);return;}
  // A real outward PUSH immediately yields to the driver's command.
  if(dir==2u){lightingStrobeStopHigh(s);s.release=false;return;}
  const int8_t action=lightingHsGestureFeedPure(s.gesture,ms,edge,s.high.armed,s.high.armedAtMs);
  if(action==LIGHTING_HS_ACTION_ARM){lightingHs2ArmAtPure(s.high,ms);s.release=false;s.highSent=false;}
  else if(action==LIGHTING_HS_ACTION_DISARM)lightingStrobeStopHigh(s);
}
static void lightingStrobeObserveFog(LightingStrobeRuntime &s,uint32_t id,uint8_t dlc,const uint8_t *data,uint32_t ms){
  if(id==0x273u&&dlc==8u){
    if(!s.fog.sent||uint32_t(ms-s.fog.sentMs)>200u||memcmp(data,s.fog.last,8)!=0){s.fog.valid=true;s.fog.ms=ms;memcpy(s.fog.data,data,8);}
  }
  if(id!=0x3c2u||dlc!=8u||(data[0]&3u)!=1u)return;
  const bool held=lightingRearFogGesturePure(data,true);
  // First observe a released gesture: enabling a saved permission never fires.
  if(lightingRearFogPermission&&s.fogKnown&&!s.fogHeld&&held&&s.fogEdges==0u&&!s.fogRelease){
    s.fogEdges=LIGHTING_REAR_FOG_FLASHES*2u;s.fogOn=false;s.fogAttempted=false;s.fogStallMs=0;
  }
  s.fogKnown=true;s.fogHeld=held;
}
// kind: 1 = 0x249 high-beam strobe, 2 = 0x273 rear-fog burst.
static uint8_t lightingStrobePrepare(LightingStrobeRuntime &s,LightingTemplate &stalk,uint32_t now,bool blinkerBusy,LightingFrame &out){
  if(!lightingHighStrobePermission||activeTurnSignalVariant!=TURN_SIGNAL_STALK)lightingStrobeStopHigh(s);
  if(s.high.armed&&(!stalk.valid||uint32_t(now-stalk.ms)>LIGHTING_STROBE_TEMPLATE_STOP_MS))lightingStrobeStopHigh(s);
  const bool owns=lightingStrobeOwns249(s);
  if(owns&&!blinkerBusy&&stalk.valid&&uint32_t(now-stalk.ms)<=LIGHTING_STROBE_TEMPLATE_FRESH_MS&&(stalk.data[2]&15u)==0u&&((stalk.data[1]>>4)&3u)!=2u){
    const bool level=s.high.armed?lightingHs2LevelPure(s.high,now):false;
    const bool due=!s.highAttempted||uint32_t(now-s.highAttemptMs)>=20u;
    const bool edge=!s.highSent||level!=s.highLevel;
    // Retry refused edges on the 20ms grid, never every task tick.
    if(due||(edge&&s.highAttempted&&level!=s.highAttemptLevel)){
      out.can_id=0x249u;out.can_dlc=4;memcpy(out.data,stalk.data,4);
      uint8_t counter=(stalk.counter+1u)&15u;
      // Leave the SCCM's next three counters to the SCCM (lightingStrobeEcho249).
      while(lightingStrobeCarCounterAhead(s,counter,3u))counter=(counter+1u)&15u;
      out.data[1]=(out.data[1]&0xc0u)|(level?0x10u:0u)|counter;
      out.data[0]=leftStalkChecksumPure(out.data,counter);
      s.highAttempted=true;s.highAttemptLevel=level;s.highAttemptMs=now;return 1u;
    }
  }
  if((s.fogEdges||s.fogRelease)&&(!s.fogAttempted||uint32_t(now-s.fogAttemptMs)>=LIGHTING_REAR_FOG_HALF_PERIOD_MS)){
    s.fogAttempted=true;s.fogAttemptMs=now;
    if(s.fog.valid&&uint32_t(now-s.fog.ms)<=1500u){
      out.can_id=0x273u;out.can_dlc=8;memcpy(out.data,s.fog.data,8);
      if(!s.fogRelease&&!s.fogOn)out.data[2]|=0x80u;else out.data[2]&=0x7fu;
      return 2u;
    }
    if(s.fogStallMs==0u)s.fogStallMs=now;
    else if(uint32_t(now-s.fogStallMs)>LIGHTING_REAR_FOG_STALL_MS){s.fogEdges=0;s.fogRelease=false;}
  }
  return 0u;
}
static void lightingStrobeSent(LightingStrobeRuntime &s,LightingTemplate &stalk,uint8_t kind,const LightingFrame &out,uint32_t now){
  if(kind==1u){
    stalk.counter=out.data[1]&15u;stalk.sent=true;stalk.sentMs=now;memcpy(stalk.last,out.data,4);
    const uint8_t i=s.echoNext;memcpy(s.echo[i],out.data,4);s.echoMs[i]=now;s.echoNext=(i+1u)%8u;if(s.echoCount<8u)s.echoCount++;
    s.highSent=true;s.highLevel=(out.data[1]&0x30u)==0x10u;
    if(!s.high.armed)s.release=false;
  }else if(kind==2u){
    s.fog.sent=true;s.fog.sentMs=now;memcpy(s.fog.last,out.data,8);s.fogStallMs=0;
    s.fogOn=(out.data[2]&0x80u)!=0u;
    if(s.fogRelease)s.fogRelease=false;else if(s.fogEdges)s.fogEdges--;
  }
}

static void lightingStrobeFailed(LightingStrobeRuntime &s,uint8_t kind,uint32_t now){
  if(kind==2u){
    if(s.fogStallMs==0u)s.fogStallMs=now;
    else if(uint32_t(now-s.fogStallMs)>LIGHTING_REAR_FOG_STALL_MS){s.fogEdges=0;s.fogRelease=false;}
  }
}
