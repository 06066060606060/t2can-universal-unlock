#line 1 "C:\\Users\\xmick\\Desktop\\T2CAN-Universal-v3.30.3-LP_YL\\build_variants\\20261127-171817-23d9e7a7\\work\\T2CAN-Universal-v3.30.4-LP_YL\\lighting\\lighting_web.h"
#pragma once
static void httpLightingStats(){
  portENTER_CRITICAL(&lightingSettingsMux);
  const bool permission=lightingPermission,running=lightingState.run.running;
  const uint8_t brakeMode=lightingBrakeMode;
  const bool highStrobe=lightingHighStrobePermission,rearFog=lightingRearFogPermission,highRunning=lightingState.strobe.high.armed,fogRunning=lightingState.strobe.fogEdges!=0u;
  const uint32_t ok=lightingTxOk,fail=lightingTxFail;
  portEXIT_CRITICAL(&lightingSettingsMux);
  String json;JsonWriterArduino jw(json);jw.boolean("ok",true);jw.boolean("apForcedHighBeam",permission);
  jw.boolean("highBeamStrobe",highStrobe);jw.boolean("rearFogStrobe",rearFog);jw.boolean("highBeamStrobeRunning",highRunning);jw.boolean("rearFogStrobeRunning",fogRunning);jw.u32("dynamicBrakeMode",brakeMode);jw.boolean("running",running);jw.boolean("apActive",lightingApSnapshot(millis()));
  jw.boolean("supported",lightingBodyBus()!=0u&&lightingTaskReady);jw.string("bus",lightingBodyBus()==1u?"CAN A":lightingBodyBus()==2u?"CAN B":"Unavailable");jw.boolean("stalkSupported",lightingBodyBus()!=0u&&lightingTaskReady&&activeTurnSignalVariant==TURN_SIGNAL_STALK);jw.u32("txOk",ok);jw.u32("txFail",fail);
  jw.finish();server.send(200,"application/json",json);
}
static void httpLightingUpdate(){
  if(!lightingBodyBus()){server.send(409,"application/json","{\"error\":\"lighting-not-supported-for-profile-topology\"}");return;}
  if(!lightingTaskReady){server.send(503,"application/json","{\"error\":\"lighting-task-unavailable\"}");return;}
  portENTER_CRITICAL(&lightingSettingsMux);bool permission=lightingPermission,highStrobe=lightingHighStrobePermission,rearFog=lightingRearFogPermission;uint8_t mode=lightingBrakeMode;portEXIT_CRITICAL(&lightingSettingsMux);
  if(!server.hasArg("apForcedHighBeam")&&!server.hasArg("dynamicBrakeMode")&&!server.hasArg("highBeamStrobe")&&!server.hasArg("rearFogStrobe")){server.send(400,"application/json","{\"error\":\"no-setting\"}");return;}
  if(server.hasArg("apForcedHighBeam")&&!httpBoolArg("apForcedHighBeam",permission)){server.send(400,"application/json","{\"error\":\"invalid-permission\"}");return;}
  if((server.hasArg("highBeamStrobe")&&!httpBoolArg("highBeamStrobe",highStrobe))||(server.hasArg("rearFogStrobe")&&!httpBoolArg("rearFogStrobe",rearFog))){server.send(400,"application/json","{\"error\":\"invalid-strobe-permission\"}");return;}
  if(server.hasArg("dynamicBrakeMode")){
    const String value=server.arg("dynamicBrakeMode");
    if(value!="0"&&value!="1"&&value!="2"){server.send(400,"application/json","{\"error\":\"invalid-brake-mode\"}");return;}
    mode=(uint8_t)value.toInt();
  }
  if(((server.hasArg("apForcedHighBeam")&&permission)||(server.hasArg("highBeamStrobe")&&highStrobe))&&activeTurnSignalVariant!=TURN_SIGNAL_STALK){server.send(409,"application/json","{\"error\":\"stalk-required\"}");return;}
  if(!lightingSettingsSave(permission,mode,highStrobe,rearFog)){server.send(503,"application/json","{\"error\":\"save-failed-or-busy\"}");return;}
  httpLightingStats();
}
