#pragma once
// Stand-ins for board I/O. Use actual H743 switch handling, scheduling and mixer.
#define MAINBOARD_H743 1
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "h743/pedal.h"
#include "h743/fill_voice.h"
#include "hit_gate.h"
#include "voice_mixer.h"
namespace Board {enum {wifiRX,wifiTX,fs1,fs2,fs3,fs4};}
struct Uart {
    Uart(int,int){}
    int available(){return 0;}
    char read(){return 0;}
    template<class T> void print(T){}
};
enum {ST77XX_YELLOW,INPUT_PULLUP,LOW};
void row(int,int,const char*,int){}
void displayFlush(bool){}
void displayClear(){}
void pinMode(int,int){}
bool closed[4]={};
int digitalRead(int pin){return closed[pin-Board::fs1]?LOW:1;}
int constrain(int v,int a,int b){return v<a?a:v>b?b:v;}
bool masked=false;
void noInterrupts(){assert(!masked);masked=true;}
void interrupts(){assert(masked);masked=false;}
void __DMB(){}
uint32_t ms=100;
uint32_t millis(){return ms;}
bool setupMode=false,paused=false,modeChanging=false,titlePending=false;
int pendingPreset=-1;
Pedal::Bank bank;
Timing::Grid grid;
Timing::Roll roll;
FillVoice fillVoice;
int16_t customSample[48000],pcm[64];
const int16_t *audioPcm[]={pcm,pcm,pcm,pcm,pcm};
uint32_t audioLengths[]={64,64,64,64,64};
VoiceMixer mixer(audioPcm,audioLengths,5);
Storage storage;
GrooveClock grooveClock;
ClockSettings clockSettings;
VolumeSettings volumeSettings;
RoutingSettings routingSettings;
PlayPattern playbackPattern;
Groove selectedGroove;
Cymbal selectedCymbal;
uint8_t crashEvery;
uint32_t customFrames,patternPhase,activeVoices,audioFrameClock,liveRead,liveWrite,fillClock;
HitGate hitGate(15000);
PanelPreferences panelPreferences(){return {};}
GrooveSettings currentGrooveSettings(){return {selectedGroove,selectedCymbal,crashEvery};}
unsigned barSteps(){return selectedGroove==Groove::Custom?bank.patterns[bank.selected].steps:grooveDefinition(selectedGroove).steps;}
unsigned barQuarters(){return barSteps()==6?3:4;}
uint32_t currentHitMask(uint32_t n){return selectedGroove==Groove::Custom?bank.patterns[bank.selected].mask(n):grooveMask(currentGrooveSettings(),n);}
void clearSequence(){roll.cancel();grid={};fillVoice.stop();pendingPreset=-1;}
void selectMode(bool){hitGate.reset();liveRead=liveWrite=patternPhase=activeVoices=0;clearSequence();mixer.stop();modeChanging=paused=false;grooveClock.configure(clockSettings,barSteps(),barQuarters());}
void applyPlayPattern(PlayPattern p){playbackPattern=p;selectMode(true);}

bool selectKit(unsigned,Storage &,const int16_t **,uint32_t *,bool){assert(false);return false;}
bool prepareKit(unsigned id,StagedKit &){assert(!masked);return id==1;}
void activateKit(const StagedKit &,Storage &){assert(masked);}
void abortKit(){}
bool beginKit(unsigned){return false;}
bool finishKit(bool){return false;}
bool appendKit(uint32_t,const uint8_t*,unsigned){return false;}
bool saveOk=true;
bool writeBank(Pedal::Bank &b){assert(!masked);++b.serial;b.checksum=b.crc();return saveOk&&b.valid();}
#include "h743/controls.inc"
