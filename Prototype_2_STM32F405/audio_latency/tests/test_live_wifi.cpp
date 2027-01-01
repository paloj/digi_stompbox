// Exercise the real UART command decoder, clock, mixer and musical transitions
// with host-side substitutes only for board I/O and storage.
#include "pedal_host.h"
void enqueue(HitGate &,bool){grooveClock.foot(audioFrameClock);}
#include "h743/wifi.inc"

char reply[512];
bool call(const char *s){strcpy(reply,"OK");return command(s,reply);}
unsigned values[119];
bool sendEdit(const char *verb="EDIT",unsigned kit=0){
    char request[512];
    int pos=snprintf(request,sizeof request,"%s ",verb);
    for(auto x:values)pos+=snprintf(request+pos,sizeof request-pos,"%u ",x);
    assert(pos<505);
    snprintf(request+pos,sizeof request-pos,"%u|Rock",kit);
    return call(request);
}
void advance(unsigned count){
    while(count--){musicalFrame();++fillClock;if(!paused)++audioFrameClock;}
}
int main(){
    storage.sd=true;bank.defaults();restore(DeviceSettings{});
    grooveClock.foot(0);advance(6000);
    assert(call("OPEN 0123456789ab")&&grooveClock.phase()==1);
    assert(call("GET"));
    char *p=reply;
    for(unsigned j=0;j<121;j++){
        char *end;
        long v=strtol(p,&end,10);assert(end!=p);
        if(j<20||j>=22)values[j<20?j:j-2]=v;
        p=end;
    }
    assert(!call("EDIT 0 0")&&grooveClock.phase()==1);
    values[118]=25;assert(!sendEdit());
    values[118]=24;values[47]=2;
    assert(sendEdit()&&bank.doubles[3]==Pedal::FillB&&bank.second[0].hold==2);
    values[7]=11;values[33]=16;values[34]=0x1004;values[19]=57;
    assert(sendEdit()&&volumeSettings.percent[6]==57);
    assert(grooveClock.running()&&mixer.activeMask()!=0&&bank.serial==0);
    advance(6001);assert(grooveClock.phase()==3);
    assert(call("FILLA")&&roll.pending);
    values[48]=33;values[9]=150;
    assert(sendEdit()&&roll.pending&&roll.pattern.notes[0]==33);
    assert(grooveClock.bpm()==150);
    values[0]=1;assert(!sendEdit());values[0]=0;
    assert(sendEdit("EDIT",2)&&!strcmp(reply,"KIT_BUSY")&&currentKit==0);
    assert(sendEdit("EDIT",1)&&currentKit==1&&grooveClock.phase()==3);
    assert(call("STATE")&&grooveClock.running());
    assert(sendEdit("SAVE",1)&&bank.serial==1&&grooveClock.running());
    saveOk=false;values[19]=0;
    assert(!sendEdit("SAVE",1)&&volumeSettings.percent[6]==57);
    action(Pedal::Tap);ms+=500;action(Pedal::Tap);
    assert(grooveClock.running()&&grooveClock.bpm()==120);
    assert(call("HEARB"));advance(1);assert(roll.active&&roll.slot==1);
    values[80]=12;
    assert(sendEdit("EDIT",1)&&roll.active&&roll.pattern.notes[0]==12);
    assert(call("PAUSE")&&paused);
    assert(call("PAUSE")&&!paused);
    assert(call("LIVE")&&!setupMode&&grooveClock.running());
    assert(!call("QUIET"));
    assert(call("OPEN 0123456789ab"));ms+=21000;serviceLink();
    assert(!setupMode&&grooveClock.running());
    puts("PASS live edits, save, fills, kit staging, stale preset, Wi-Fi disconnect and timeout");
}
