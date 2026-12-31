#include "board.h"
#include "sample.h"
#include "voice_mixer.h"
#include "settings.h"
#include "hit_gate.h"
#include "firmware_version.h"
#include "display.h"

namespace {
Storage storage;
VoiceMixer mixer(audioPcm, audioLengths, audioClipCount);
GrooveClock grooveClock;
ClockSettings clockSettings;
VolumeSettings volumeSettings;
RoutingSettings routingSettings;
PlayPattern playbackPattern;
Groove selectedGroove;
Cymbal selectedCymbal;
uint8_t crashEvery;
constexpr bool liveMode=true, waiting=false, ready=true;
constexpr uint32_t successes=0, lastLatencyUs=0;
volatile uint32_t patternPhase=0, activeVoices=0, audioFrameClock=0;
volatile uint32_t liveRead=0, liveWrite=0, liveAccepted=0, liveOverflow=0, remoteHits=0;
volatile uint32_t callbacks=0, dmaErrors=0;
uint32_t events[8];
HitGate hitGate(15000), radioGate(15000);
DeviceSettings saved, observed;
bool settingsPending=false, settingsError=false;
I2S_HandleTypeDef audio{};
DMA_HandleTypeDef tx{};
alignas(32) uint16_t pcm[128];
volatile bool modeChanging=true;

GrooveSettings currentGrooveSettings() { return {selectedGroove, selectedCymbal, crashEvery}; }
uint32_t currentHitMask(uint32_t phase) {
    return playbackPattern==PlayPattern::Groove ? grooveMask(currentGrooveSettings(),phase)
                                               : patternMask(playbackPattern,phase);
}
void selectMode(bool) {
    noInterrupts();
    mixer.stop();
    activeVoices=patternPhase=liveRead=liveWrite=0;
    hitGate.reset();
    radioGate.reset();
    modeChanging=false;
    const auto def=grooveDefinition(selectedGroove);
    grooveClock.configure(clockSettings, def.steps,
        selectedGroove==Groove::Ballad68 || selectedGroove==Groove::Waltz34 ? 3 : 4);
    interrupts();
}
void serviceSettings(bool force=false) {
    static uint32_t changed=0, checked=0;
    const auto now=millis();
    if (!force && now-checked<100) return;
    checked=now;
    DeviceSettings s{playbackPattern,currentGrooveSettings(),clockSettings,panelPreferences(),
                     volumeSettings,true,routingSettings};
    if (!SettingsCodec::equal(observed,s)) { observed=s; changed=now; settingsError=false; }
    settingsPending=!SettingsCodec::equal(saved,s);
    if (!settingsPending && !force) { settingsError=false; return; }
    if (!force && (settingsError || now-changed<2000)) return;
    noInterrupts();
    bool quiet=!activeVoices && liveRead==liveWrite && !grooveClock.running() && !grooveClock.learning()
               && !grooveClock.awaitingTempo();
    interrupts();
    if (!quiet) return;
    // The external SPI chip is independent of audio DMA. Never mask IRQs for flash I/O.
    settingsError=!storage.settings || !settingsSave(s);
    if (!settingsError) { saved=s; settingsPending=false; }
    else Serial.println("Settings not saved: check SPI flash / SB3");
}
#include "../live_controls.inc"

void enqueue(HitGate &gate, bool radio) {
    const auto now=micros();
    const uint32_t key=__get_PRIMASK();
    __disable_irq();
    if (!modeChanging && gate.allows(now)) {
        const auto w=liveWrite;
        if (w-liveRead<8) {
            events[w%8]=audioFrameClock;
            __DMB();
            liveWrite=w+1;
            gate.accepted(now);
            ++liveAccepted;
            if (radio) ++remoteHits;
        } else ++liveOverflow;
    }
    __set_PRIMASK(key);
}
void fill(unsigned offset) {
    ++callbacks;
    panelEncoderTick();
    if (liveRead!=liveWrite) {
        __DMB();
        const auto when=events[liveRead%8];
        ++liveRead;
        if (playbackPattern==PlayPattern::Groove) grooveClock.foot(when);
        else mixer.startMask(currentHitMask(patternPhase++));
    }
    for (unsigned i=offset; i<offset+64; i+=2) {
        if (playbackPattern==PlayPattern::Groove) {
            if (grooveClock.tick(audioFrameClock)) mixer.startMask(currentHitMask(grooveClock.phase()-1));
            if (grooveClock.takeCountHit()) mixer.startCount();
            if (grooveClock.takeStopCrash()) mixer.start(4);
            patternPhase=grooveClock.phase();
        }
        ++audioFrameClock;
        auto frame=mixer.nextStereo();
        pcm[i]=frame.left;
        pcm[i+1]=frame.right;
    }
    activeVoices=mixer.activeMask();
    if (SCB->CCR & SCB_CCR_DC_Msk) SCB_CleanDCache_by_Addr((uint32_t*)(pcm+offset),128);
}
bool startAudio() {
    // HSE 25 MHz. PLL2P = 5 MHz * (98 + 2490/8192) / 5. BCK divides by 32.
    RCC_PeriphCLKInitTypeDef c{};
    c.PeriphClockSelection=RCC_PERIPHCLK_SPI123;
    c.Spi123ClockSelection=RCC_SPI123CLKSOURCE_PLL2;
    c.PLL2.PLL2M=5; c.PLL2.PLL2N=98; c.PLL2.PLL2FRACN=2490;
    c.PLL2.PLL2P=5; c.PLL2.PLL2Q=6; c.PLL2.PLL2R=8;
    c.PLL2.PLL2RGE=RCC_PLL2VCIRANGE_2;
    c.PLL2.PLL2VCOSEL=RCC_PLL2VCOWIDE;
    if (HAL_RCCEx_PeriphCLKConfig(&c)!=HAL_OK) return false;
    auto hz=HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI123);
    if (hz<98290000 || hz>98320000) return false;
    __HAL_RCC_SPI2_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitTypeDef gpio{};
    gpio.Pin=GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_15;
    gpio.Mode=GPIO_MODE_AF_PP; gpio.Alternate=GPIO_AF5_SPI2; gpio.Speed=GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB,&gpio);
    tx.Instance=DMA1_Stream4;
    tx.Init.Request=DMA_REQUEST_SPI2_TX; tx.Init.Direction=DMA_MEMORY_TO_PERIPH;
    tx.Init.MemInc=DMA_MINC_ENABLE; tx.Init.PeriphDataAlignment=DMA_PDATAALIGN_HALFWORD;
    tx.Init.MemDataAlignment=DMA_MDATAALIGN_HALFWORD;
    tx.Init.Mode=DMA_CIRCULAR; tx.Init.Priority=DMA_PRIORITY_HIGH;
    if (HAL_DMA_Init(&tx)!=HAL_OK) return false;
    audio.Instance=SPI2;
    audio.Init.Mode=I2S_MODE_MASTER_TX; audio.Init.Standard=I2S_STANDARD_PHILIPS;
    audio.Init.DataFormat=I2S_DATAFORMAT_16B_EXTENDED; audio.Init.AudioFreq=48000;
    __HAL_LINKDMA(&audio,hdmatx,tx);
    if (HAL_I2S_Init(&audio)!=HAL_OK) return false;
    HAL_NVIC_SetPriority(DMA1_Stream4_IRQn,2,0);
    HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
    if (SCB->CCR & SCB_CCR_DC_Msk) SCB_CleanDCache_by_Addr((uint32_t*)pcm,sizeof pcm);
    if (HAL_I2S_Transmit_DMA(&audio,pcm,128)!=HAL_OK) return false;
    delay(10);
    return callbacks>=4 && dmaErrors==0;
}
void dashboard() {
    static uint32_t prev=0,lastDma=0;
    if (millis()-prev<150) return;
    prev=millis();
    char s[32];
    bool stalled=callbacks==lastDma || dmaErrors;
    lastDma=callbacks;
    snprintf(s,sizeof s,"%3u BPM %s ",clockSettings.bpm,stalled?"ERR":"   ");
    row(3,2,s,stalled?ST77XX_RED:ST77XX_GREEN);
    snprintf(s,sizeof s,"HITS %06lu   RF %06lu",liveAccepted%1000000UL,remoteHits%1000000UL);
    row(27,1,s,ST77XX_WHITE);
    snprintf(s,sizeof s,"KIT %-6s SD %s SPI %s",storage.source,storage.sd?"OK":"--",storage.settings?"OK":"--");
    row(42,1,s,ST77XX_CYAN);
    row(55,1,storage.message,ST77XX_YELLOW);
    snprintf(s,sizeof s,"Q:%06lX  DROP:%04lu",storage.qspiId,liveOverflow%10000UL);
    row(68,1,s,ST77XX_WHITE);
    bool beat;
    noInterrupts(); beat=grooveClock.beatOn(audioFrameClock); interrupts();
    displayFlush(beat);
}
}
extern "C" void DMA1_Stream4_IRQHandler() { HAL_DMA_IRQHandler(&tx); }
extern "C" void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *) { fill(0); }
extern "C" void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *) { fill(64); }
extern "C" void HAL_I2S_ErrorCallback(I2S_HandleTypeDef *) { ++dmaErrors; }

void setup() {
    Serial.begin(115200);
    panelBegin();
    displayBegin();
    row(4,1,"DIGI / CHECKING STORAGE",ST77XX_WHITE);
    displayFlush(false);
    const int16_t *clips[5]; uint32_t lengths[5];
    for(unsigned i=0;i<5;++i){clips[i]=audioPcm[i]; lengths[i]=audioLengths[i];}
    storage=loadStorage(clips,lengths);
    mixer=VoiceMixer(clips,lengths,5);
    settingsLoad(saved);
    storage.settings=settingsAvailable();
    saved.live=true;
    observed=saved;
    panelConfigure(saved.panel);
    playbackPattern=saved.pattern; selectedGroove=saved.groove.groove;
    selectedCymbal=saved.groove.cymbal; crashEvery=saved.groove.crashEvery;
    clockSettings=saved.clock; volumeSettings=saved.volumes; routingSettings=saved.routing;
    mixer.setVolumes(volumeSettings,true); mixer.setRouting(routingSettings,true);
    selectMode(true);
    displayClear();
    if (!startAudio()) {
        row(5,1,"I2S / DMA ERROR",ST77XX_RED);
        displayFlush(false);
        panelMessage("I2S / DMA ERROR","Check CLK");
        for (;;) { Serial.println("I2S start failed"); delay(1000); }
    }
    pinMode(Board::piezo,INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(Board::piezo), +[](){enqueue(hitGate,false);}, RISING);
#ifdef REMOTE_TRIGGER
    pinMode(Board::remote,INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(Board::remote), +[](){enqueue(radioGate,true);}, FALLING);
#endif
}
void loop() {
    if (Serial.available()) {
        int c=Serial.read();
        if (c=='t') enqueue(hitGate,false);
        if (c=='?') {
            Serial.print("Mainboard " STOMPBOX_FIRMWARE_VERSION " SPI="); Serial.print(storage.spiId,HEX);
            Serial.print(" QSPI="); Serial.print(storage.qspiId,HEX);
            Serial.print(" Kit="); Serial.print(storage.source); Serial.print(" "); Serial.println(storage.message);
            Serial.print("DMA blocks/errors "); Serial.print(callbacks); Serial.print("/"); Serial.println(dmaErrors);
            Serial.print("hits/radio/drops "); Serial.print(liveAccepted); Serial.print("/");
            Serial.print(remoteHits); Serial.print("/"); Serial.println(liveOverflow);
        }
    }
    servicePanel();
    serviceSettings();
    dashboard();
}
