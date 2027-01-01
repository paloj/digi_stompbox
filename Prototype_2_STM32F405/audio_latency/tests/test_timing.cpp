#define MAINBOARD_H743 1
#include "h743/pedal.h"
#include "voice_mixer.h"
#include <assert.h>
#include <stdio.h>
using namespace Timing;
int main(){
    for(unsigned steps=6;steps<=16;steps+=2){
        if(steps==10||steps==14)continue;
        Grid grid;
        unsigned n=0;
        for(unsigned t=0;t<48000;t++){
            bool step=t%(48000/steps)==0;
            if(grid.advance(step,t/(48000/steps)+1,steps,t,48000/steps)){
                assert(grid.pulse==n && t==n*1000); n++;
            }
        }
        assert(n==48);
    }
    assert(boundary(Half,24,4) && !boundary(Half,12,4));
    assert(boundary(Beat,16,3) && boundary(Beat,36,4));
    assert(boundary(Bar,0,3) && !boundary(Bar,47,3));
    for(unsigned length=0;length<4;length++){
        Options o;assert(o.start==Bar && o.length==2 && !o.crash);o.start=End;o.crash=1;o.length=length;
        Roll r;r.request(o,1,false,true,4,96000);
        int start=-1,crash=-1,hits=0;
        for(unsigned p=39;p<200;p++){
            auto note=r.advance(p*2000,true,p%48);
            if(note==Snare){if(start<0) start=p;hits++;}
            if(note==Crash) crash=p;
        }
        assert(start>=39 && crash%48==0 && unsigned(crash-start)==o.duration());
        assert(unsigned(hits)==4u<<length);
    }
    Options o;o.length=0;o.hold=1;o.type=1;o.crash=0;o.start=Now;
    Roll r;r.request(o,0,true,true,4,96000);
    unsigned notes=0;
    for(unsigned t=0;t<48000;t++){
        auto note=r.advance(t,false,0);
        if(note!=Silent){assert(t==6000*notes && note>=High && note<=Low);++notes;}
    }
    assert(notes==8 && r.active);
    r.held=false;assert(r.advance(48000,false,0)==Silent && !r.active);
    for(unsigned hold=1;hold<=2;++hold){
        o.hold=hold;r.request(o,0,true,true,4,96000);
        for(unsigned t=0;t<30000;t++)r.advance(t,false,0);
        r.held=false;r.advance(30000,false,0);
        assert(r.active==(hold==1));
        for(unsigned t=30001;t<=48000;t++)r.advance(t,false,0);
        assert(!r.active);
    }
    o.start=Beat;o.hold=1;r.request(o,0,true,true,4,96000);
    for(unsigned pulse=12;pulse<=30;++pulse)r.advance(0,true,pulse);
    r.held=false;
    for(unsigned pulse=31;pulse<48;++pulse){r.advance(0,true,pulse);assert(r.active);}
    r.advance(0,true,0);assert(!r.active);
    o.start=Bar;o.type=3;r.request(o,1,false,false,4,96000);
    assert(r.advance(50,false,1)==Custom);
    r.cancel();assert(!r.active && !r.pending);
    FillPattern pattern;
    pattern.notes[0]=3;pattern.notes[31]=255;
    o.type=4;o.start=Now;o.length=3;o.crash=1;
    r.request(o,1,false,true,4,96000,1,&pattern);
    for(unsigned t=0;t<192000;t++) {
        assert(r.advance(t,false,0)==Silent);
        assert(r.mask==(t==0?3:t==186000?255:0));
    }
    assert(r.advance(192000,false,0)==Crash && !r.mask && !r.active);
    o.start=End;o.length=0;
    pattern.notes[2]=0x80;
    r.request(o,0,false,true,3,72000,0,&pattern);
    for(unsigned t=0;t<48;t++){
        r.advance(t,true,t);assert(r.mask==(t==36?3:t==44?128:0));
    }
    Pedal::Bank b;b.defaults();b.serial=1;
    for(unsigned i=0;i<8;i++){
        assert(b.options[i].type==4 && b.second[i].type==4);
        assert(b.options[i].duration()==48 && b.second[i].duration()==48);
        for(unsigned j=0;j<16;j++){
            assert(b.fills[i][0].notes[j]==2);
            assert(b.fills[i][1].notes[j]==(1u<<(5+j%3)));
        }
    }
    b.patterns[1].tracks[7]=0x8001;b.options[1]=o;
    b.checksum=b.crc();assert(b.valid());
    assert(b.patterns[1].mask(15)==128 && b.patterns[1].mask(16)==128);
    b.patterns[1].steps=0;b.checksum=b.crc();assert(!b.valid());
    int16_t pcm[1]={32000};
    const int16_t *clips[8]={pcm,pcm,pcm,pcm,pcm,pcm,pcm,pcm};
    uint32_t lengths[8]={1,1,1,1,1,1,1,1};
    VoiceMixer m(clips,lengths,8);m.startMask(255);
    assert(m.activeMask()==255 && m.nextStereo(30000).left==32767);
    puts("PASS 6/8/12/16 grids, quantization, fills, held repeat, custom pattern, tom mixing");
}
