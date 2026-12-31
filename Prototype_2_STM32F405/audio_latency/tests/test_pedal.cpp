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
    Pedal::Switch sw;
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
    puts("PASS switches, settings bank and UART frames");
}
