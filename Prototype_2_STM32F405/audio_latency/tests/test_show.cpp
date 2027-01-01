#include "pedal_host.h"

// One virtual 15-minute set per process. Pin sampling every millisecond.
// No radio, wall-clock scheduling, card latency or analog input model.
int16_t samples[5][96000];
unsigned frame,stepsPlayed,fillStarts,starts,crashes,counts,peak,clipped,nonzero;
unsigned lastStart,lastChange,heldStart,heldEnd;
bool four,tapMode;
void event(const char *source,const char *label){
    printf("%u\t%s\t%s\t%u\t%u\t%s\t%u\t%d\t%u\n",frame,source,label,bank.selected+1,
           grooveClock.bpm(),paused?"Pause":grooveClock.counting()?"Count":grooveClock.awaitingTempo()?"Learn":
           grooveClock.running()?"Play":"Stop",grooveClock.phase(),pendingPreset+1,mixer.activeMask());
}
void render(){
    bool active=roll.active;
    unsigned before=bank.selected,phase=grooveClock.phase();
    musicalFrame();
    if(bank.selected!=before){
        lastChange=frame;
        assert(grooveClock.running()&&grooveClock.phase()==1&&grid.pulse==0);
        event("AUTO","Medley · uusi preset tahdin ykkösellä");
    }
    if(!active&&roll.active){
        assert(roll.freeRun||grid.pulse==0);
        if(roll.held)heldStart=frame;
        ++fillStarts;event("AUTO",roll.slot?"Filli B soi":"Filli A soi");
    }
    if(active&&!roll.active){
        if(heldStart&&!heldEnd){
            heldEnd=frame;
            if((heldEnd-heldStart)%108000) event("RISK","Pitkä filli päättyi kesken toisen tahdin");
        }
        event("AUTO","Filli päättyi");
    }
    if(grooveClock.phase()!=phase||bank.selected!=before){
        ++stepsPlayed;
        if(grooveClock.phase()==1){
            assert(mixer.activeMask()&1);
            ++starts;lastStart=frame;event("AUTO","Kompin ykkönen");
        }
    }
    auto out=mixer.nextStereo(fillVoice.next());
    unsigned mag=out.left<0?-int(out.left):out.left;
    if(mag>peak)peak=mag;
    if(mag)++nonzero;
    if(out.left==32767||out.left==-32768||out.right==32767||out.right==-32768)++clipped;
    ++fillClock;if(!paused)++audioFrameClock;
    ++frame;
}
void until(unsigned t){
    assert(t*48>=frame);
    while(frame<t*48){
        ms=frame/48;scanSwitches();
        for(unsigned i=frame%48;i<48;i++)render();
    }
    ms=t;
}
const char *bindingName(unsigned a){
    switch(a){
        case Pedal::Tap:return "Tap tempo";
        case Pedal::Previous:return "Previous preset";
        case Pedal::Next:return "Next preset";
        case Pedal::PlayPause:return "Play / pause";
        case Pedal::Fill:return "Fill A";
        case Pedal::FillB:return "Fill B";
        default:return "Other";
    }
}
void press(unsigned t,unsigned key,const char *purpose,unsigned length=110,bool bounce=false){
    until(t);
    assert(key>=1&&key<=(four?4:2));
    unsigned i=key-1;
    char source[12];snprintf(source,sizeof source,"FS%u",key);
    event(source,purpose);closed[i]=true;
    if(bounce){
        until(t+3);closed[i]=false;event("TEST","Kosketin aukesi 3 ms jälkeen");
        until(t+7);closed[i]=true;event("TEST","Kosketin sulkeutui vakaasti");
    }
    if(length>=20){
        until(t+20+(bounce?7:0));scanSwitches();
        assert(buttons[i].stable);
        event("EDGE",buttons[i].twice?"Odota toista painallusta":
              bindingName(bank.doubles[i]?bank.doubles[i]:bank.binding(i,buttons[i].playingAtEdge)));
    }
    until(t+length);closed[i]=false;event(source,"Vapautus");
    until(t+length+20);scanSwitches();assert(!buttons[i].stable);
}
void back(unsigned t,const char *label){
    until(t);
    // Model the HomeTempoReset action after the panel has debounced BACK.
    if(!grooveClock.toggleNextCount()){selectMode(true);grooveClock.resetTempo();}
    else {hitGate.reset();mixer.stop();}
    event("BACK",label);
}
void stomp(unsigned t,const char *label){
    until(t);event("STOMP",label);
    if(paused||!hitGate.allows(t*1000)){
        event("AUTO",paused?"Tauko ohitti polkaisun":"15 ms portti hylkäsi kaksoisiskun");return;
    }
    hitGate.accepted(t*1000);
    bool stop=grooveClock.stopArmed(audioFrameClock),learn=grooveClock.awaitingTempo();
    grooveClock.foot(audioFrameClock);render();
    if(stop){
        assert(!grooveClock.running()&&(mixer.activeMask()&16));++crashes;
        event("AUTO","Pysähdys ja crash");
    }else if(learn){
        assert(mixer.activeMask()&4);++counts;
        event("AUTO","Alkulaskun hi-hat");
    }else event("AUTO","Polkaisun jälkeinen tempo");
}
void count(unsigned start,unsigned gap,unsigned bpm){
    back(start-gap*4-400,"Valmistele alkulasku");
    for(unsigned n=4;n;n--){
        unsigned t=start-gap*n;
        stomp(t,"Alkulasku");
        if(start==18000&&n==4)stomp(t+8,"Kaksoisisku");
    }
    until(start+1);
    assert(lastStart==start*48&&grooveClock.bpm()==bpm);
}
void breakAndReturn(unsigned start,unsigned end,bool mistake){
    const auto bpm=grooveClock.bpm();
    if(four){
        press(start,3,mistake?"Vahinkotauko":"Tauko laulun ajaksi");
        assert(paused);const auto frozen=audioFrameClock;
        if(!mistake)stomp(start+500,"Tahaton polkaisu tauolla");
        press(end,3,"Jatka samasta kohdasta");
        assert(!paused&&audioFrameClock==frozen+110*48);
    }else{
        stomp(start,mistake?"Tahaton pysäytys":"Tauko laulun ajaksi");
        assert(!grooveClock.running());
        stomp(end,"Jatka tahdin alusta");
        assert(lastStart==end*48);
    }
    assert(grooveClock.running()&&grooveClock.bpm()==bpm);
}
void stop(unsigned t){stomp(t,"Lopeta kappale");assert(!grooveClock.running());}
int main(int argc,char **argv){
    setbuf(stdout,nullptr);assert(argc==3);
    // Scenario 3 uses all four switches with a dedicated tempo key.
    tapMode=atoi(argv[1])==3;
    four=tapMode||atoi(argv[1])==4;
    FILE *f=fopen(argv[2],"rb");assert(f);
    for(unsigned i=0;i<5;i++){
        audioPcm[i]=samples[i];audioLengths[i]=i==2?24000:96000;
        assert(fread(samples[i],2,audioLengths[i],f)==audioLengths[i]);
    }
    fclose(f);mixer=VoiceMixer(audioPcm,audioLengths,5);
    bank.defaults();
    const Groove styles[]={Groove::Rock,Groove::Ballad68,Groove::Pop,Groove::Disco,Groove::Funk};
    const int tempos[]={100,80,120,132,96};
    for(int i=0;i<5;i++){
        DeviceSettings s;s.clock.bpm=tempos[i];s.groove.groove=styles[i];
        if(i==2&&!tapMode)s.clock.mode=FootMode::Tempo;
        bank.presets[i]=SettingsCodec::encode(s,1);
    }
    bank.playing[0]=Pedal::Fill;bank.playing[1]=four&&!tapMode?Pedal::FillB:Pedal::Next;
    bank.actions[2]=Pedal::PlayPause;bank.actions[3]=tapMode?Pedal::Tap:Pedal::Next;
    bank.options[1].hold=1;
    bank.serial=1;bank.checksum=bank.crc();assert(bank.valid());
    assert(loadPreset(0));scanSwitches(true);
    event("BOOT","Valmis viiden presetin pankki, sama rumpusetti");
    press(1200,2,"Tarkista seuraava preset",110,true);assert(bank.selected==1);
    press(2000,1,"Takaisin ensimmäiseen");assert(bank.selected==0);
    stomp(3000,"Äänikoe");assert(grooveClock.running());
    stop(8000);
    press(11000,2,"Liian lyhyt hipaisu",10);assert(bank.selected==0);
    count(18000,600,100);
    press(42000,1,"Filli säkeistön jälkeen");
    if(four&&!tapMode){
        press(61500,2,"Väärä filli B jonoon");
        assert(roll.pending&&roll.slot==1);
        press(61800,1,"Korvaa jonossa oleva B fillillä A");
        assert(roll.pending&&roll.slot==0);
    }else press(61800,1,"Filli kertosäkeeseen");
    breakAndReturn(82000,86000,false);
    if(!four){
        bank.doubles[0]=Pedal::FillB;
        press(119000,1,"Kaksoispainalluksen ensimmäinen isku");
        assert(!roll.pending);
        press(119190,1,"Kaksoispainalluksen toinen isku");
        assert(roll.pending&&roll.slot==1);
        bank.doubles[0]=Pedal::Off;
    }else press(119000,tapMode?1:2,"Toinen kertosäe");
    press(172500,1,"Loppufilli");
    stop(183000);
    press(183300,2,"Vaihda nopeasti seuraavaan crashin soidessa");
    assert(!roll.active&&!mixer.activeMask());
    assert(bank.selected==1);
    count(192000,750,80);
    press(214000,1,"Pidä filliä pohjassa",4200);
    until(224000);assert(heldStart&&heldEnd>heldStart);
    assert(heldEnd-heldStart==216000);
    press(260000,four&&!tapMode?2:1,"Filli ennen väliosaa");
    breakAndReturn(296000,296600,true);
    press(340000,1,"Päätösfilli");
    stop(357000);
    press(359500,2,"Valitse P3");
    press(360000,2,"Ylimääräinen painallus vie P4:ään");
    assert(bank.selected==3);
    press(360500,1,"Korjaa valinta P3:een");assert(bank.selected==2);
    count(366000,500,120);
    if(tapMode){
        press(376000,4,"Aloita tap tempo kesken soiton");
        press(376480,4,"Kiihdytä 125 BPM:ään");
        assert(grooveClock.running()&&grooveClock.bpm()==125);
        press(376960,4,"Vahvista uusi tempo");
        assert(grooveClock.running()&&grooveClock.bpm()==125);
    }else{
        stomp(376000,"Uusi tempo pitkän tauon jälkeen");
        assert(grooveClock.running()&&grooveClock.bpm()==120);
        stomp(376480,"Kiihdytä 125 BPM:ään");
        stomp(376960,"Vahvista uusi tempo");
        assert(grooveClock.running()&&grooveClock.bpm()==125);
    }
    press(409000,1,"Filli ennen kertosäettä");
    press(490000,four&&!tapMode?2:1,"Väliosa");
    press(533650,four&&!tapMode?4:2,"Medley · P4 seuraavan tahdin alussa");
    assert(pendingPreset==3&&bank.selected==2);
    for(unsigned t=533781;t<536000&&!lastChange;t++)until(t);
    assert(lastChange&&grooveClock.bpm()==132);
    assert(lastChange==(tapMode?25698240u:25697721u));
    for(int n=1;n<=4;n++)stomp(lastChange/48+417*n,"Nosta tempoa 144 BPM:ään");
    assert(grooveClock.bpm()==144&&grooveClock.running());
    press(554000,1,"Filli nopeassa osassa");
    press(622000,four&&!tapMode?2:1,"Filli ennen breikkiä");
    breakAndReturn(641000,644000,false);
    press(685000,1,"Medleyn loppufilli");
    stop(701000);
    press(703500,2,"Valitse P5");assert(bank.selected==4);
    back(706000,"Aloita laskenta");
    stomp(706500,"Keskeytyvä alkulasku");
    back(707000,"Peru aloitus · seuraava laskenta pois");
    assert(!grooveClock.nextCountEnabled());
    count(713000,625,96);
    press(733000,1,"Ensimmäinen kertosäe");
    press(786000,four&&!tapMode?2:1,"Soolon alku");
    press(860000,1,"Viimeinen kertosäe");
    press(888500,four&&!tapMode?2:1,"Viimeinen filli");
    stop(893000);
    until(900000);
    assert(frame==43200000&&nonzero&&counts==17&&!clipped);
    assert(!grooveClock.running()&&!roll.pending&&!roll.active&&!mixer.activeMask()&&!fillVoice.busy()&&pendingPreset==-1);
    event("END","Keikka päättyi · äänet vaimentuneet");
    fprintf(stderr,"%u %u %u %u %u %u %u %u %u\n",frame,stepsPlayed,fillStarts,starts,crashes,counts,peak,clipped,nonzero);
}
