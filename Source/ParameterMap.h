// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
namespace genloss {
struct ParamSpec {const char* id;const char* label;float min,max,step,initial;const char* unit;};
inline constexpr std::array<ParamSpec,21> params {{{"generation","GENERATION",0,12,.01f,1,"copies"},
 {"drive","DRIVE",-12,24,.1f,3,"dB"},{"bias","BIAS",0,1,.001f,.5f,""},
 {"age","TAPE AGE",0,1,.001f,.15f,""},{"wow","WOW",0,1,.001f,.1f,""},
 {"flutter","FLUTTER",0,1,.001f,.08f,""},{"wear","WEAR",0,1,.001f,.08f,""},
 {"noise","NOISE",0,1,.001f,.12f,""},{"bump","HEAD BUMP",0,1,.001f,.2f,""},
 {"width","WIDTH",0,2,.001f,1,""},{"mix","MIX",0,1,.001f,1,""},
 {"output","OUTPUT",-24,12,.1f,0,"dB"},{"input","INPUT",-24,24,.1f,0,"dB"},
 {"hum","HUM",0,1,.001f,0,""},{"drift","STEREO DRIFT",0,2,.001f,1,""},
 {"softness","TRANSIENT SOFT",0,1,.001f,0,""},{"hfLoss","HF LOSS",0,1,.001f,0,""},
 {"transportRate","TAPE RATE",.25f,2,.001f,1,"x"},{"brake","BRAKE",.05f,4,.01f,.6f,"s"},
 {"startup","STARTUP",.05f,4,.01f,.6f,"s"},{"humHz","HUM FREQ",50,60,10,60,"Hz"}}};
struct Preset {const char* name;int model,speed;float generation,drive,age,wow,flutter,wear,noise,bump,width,mix;};
inline constexpr std::array<Preset,15> presets {{{"01 / First Print",0,1,1,3,.1f,.08f,.05f,.03f,.08f,.15f,1,1},
 {"02 / Studio Glue",0,2,2,5,.15f,.06f,.05f,.02f,.06f,.25f,1,1},
 {"03 / Living Room Dub",1,1,3,5,.25f,.2f,.15f,.12f,.18f,.3f,.9f,1},
 {"04 / Archive No. 7",2,0,7,4,.65f,.35f,.25f,.4f,.4f,.2f,.8f,1},
 {"05 / Ghost of a Copy",2,0,12,1,.9f,.5f,.4f,.65f,.5f,.2f,.65f,1},
 {"06 / Pocket Memory",3,0,4,6,.45f,.3f,.35f,.25f,.3f,.35f,.85f,1},
 {"07 / Parallel Print",1,1,5,8,.4f,.3f,.2f,.2f,.15f,.25f,1.1f,.35f},
 {"08 / Drum Bus Warmth",0,1,2,6,.18f,.04f,.06f,.02f,.02f,.3f,1,.65f},
 {"09 / Vocal Velvet",0,2,1,2,.12f,.03f,.02f,0,.01f,.1f,1,.8f},
 {"10 / Bass Print",1,1,2,5,.2f,.02f,.03f,0,0,.4f,1,1},
 {"11 / Sample Patina",1,0,4,4,.5f,.2f,.12f,.2f,.15f,.2f,.9f,.8f},
 {"12 / Mix Master",0,2,1,1,.05f,.01f,.01f,0,0,.08f,1,1},
 {"13 / Broken Archive",2,0,8,5,.8f,.5f,.35f,.65f,.3f,.1f,.8f,1},
 {"14 / Gentle Movement",0,1,2,0,.15f,.18f,.12f,0,.02f,.1f,1.15f,.6f},
 {"15 / Dub Texture",3,0,5,7,.55f,.3f,.25f,.3f,.2f,.3f,.9f,.6f}}};
}
