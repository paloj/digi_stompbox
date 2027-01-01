#include <assert.h>
#include "h743/link.h"
#include "h743/pedal.h"
struct Port {
    char buf[1200]={};
    void print(const char *s){strcat(buf,s);}
    void print(char c){buf[strlen(buf)]=c;}
};
int main(){
    Port port;
    char data[1050]="DATA 100 ";
    memset(data+9,'a',1024);
    Link::send(port,0xdeadbeef,data);
    Link::Reader r;
    for(int pass=0;pass<2;pass++){
        const char *result=nullptr;
        for(char *p=port.buf;*p;++p) result=r.read(*p);
        assert(pass?!result:(result && r.id==0xdeadbeef && !strcmp(data,result)));
        port.buf[50]='b';
    }
    Pedal::Bank b;
    b.defaults();b.serial=1;b.checksum=b.crc();
    assert(b.valid());
    for(const auto &record:b.presets){
        DeviceSettings preset;
        assert(SettingsCodec::decode(record,preset));
        assert(preset.pattern==PlayPattern::Groove && preset.groove.groove==Groove::Rock);
        assert(preset.groove.cymbal==Cymbal::Hihat && preset.clock.mode==FootMode::Continue);
        assert(preset.clock.rate==FootRate::Quarter && preset.clock.crashOnStop && preset.clock.startCounter);
        assert(preset.clock.stopDelaySeconds==4 && preset.clock.countBeats==4);
    }
    assert(!Pedal::isPlaying(false,false,false,false));
    assert(Pedal::isPlaying(false,true,false,false));
    assert(Pedal::isPlaying(false,false,true,false));
    assert(Pedal::isPlaying(false,false,false,true));
    assert(!Pedal::isPlaying(true,true,true,true));
    for(unsigned i=0;i<4;i++) {
        assert(b.binding(i,true)==b.binding(i,false));
        b.playing[i]=Pedal::Fill+i;
        assert(b.binding(i,true)==Pedal::Fill+i && b.binding(i,false)==b.actions[i]);
    }
    b.playing[0]=255;b.checksum=b.crc();assert(!b.valid());
    b.playing[0]=Pedal::Off;b.checksum=b.crc();assert(b.valid());
    b.presets[2].words[4]^=1;
    assert(!b.valid());
    Pedal::Bank legacy;
    legacy.defaults();legacy.serial=1;legacy.playing[0]=Pedal::FillB;
    legacy.fills[2][1].notes[4]=42;
    const auto offset=offsetof(Pedal::Bank,doubles);
    const uint32_t crc=~Kit::update(~0u,reinterpret_cast<const uint8_t*>(&legacy),offset);
    memcpy(legacy.doubles,&crc,4);
    assert(legacy.migrate(offset)&&legacy.playing[0]==Pedal::FillB&&legacy.fills[2][1].notes[4]==42);
    for(auto a:legacy.doubles)assert(a==Pedal::Off);
    Pedal::Switch sw;
    assert(sw.press(100,Pedal::Fill,0)==Pedal::Fill);
    assert(!sw.press(200,Pedal::Fill,Pedal::FillB));
    assert(!sw.expire(479)&&sw.expire(480)==Pedal::Fill&&!sw.expire(481));
    assert(!sw.press(UINT32_MAX-60,Pedal::Next,Pedal::Stop));
    assert(sw.press(80,Pedal::Next,Pedal::Stop)==Pedal::Stop&&!sw.expire(500));
    assert(!sw.edge(true,10,false,true));
    assert(sw.edge(true,31,false,false) && sw.playingAtEdge);
    sw.reset(true);
    assert(!sw.edge(true,60,true));
    assert(!sw.edge(false,100,false) && !sw.edge(false,121,false));
    assert(!sw.edge(true,150,false) && !sw.edge(false,158,false));
    assert(!sw.edge(true,161,false) && !sw.edge(true,179,false));
    assert(sw.edge(true,181,false) && !sw.edge(true,205,false));
    assert(!sw.edge(false,UINT32_MAX-10,true) && sw.edge(false,10,true));
    assert(!sw.edge(true,50,true) && sw.edge(true,71,true));
    GrooveClock live;
    live.configure({FootMode::Tempo,FootRate::Quarter,120,true},8,4);
    live.foot(0);assert(live.tick(0));live.foot(480000);
    assert(live.running()&&!live.stopArmed(480000)&&live.bpm()==120);
    live.foot(503040);assert(live.bpm()==125);
    live.stopFromSwitch();
    assert(!live.running()&&live.takeStopCrash()&&!live.takeStopCrash());
    puts("PASS switches, settings bank and UART frames");
}
