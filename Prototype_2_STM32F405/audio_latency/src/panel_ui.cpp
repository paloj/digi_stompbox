#include "panel_ui.h"
#include "firmware_version.h"
#include "settings.h"

namespace { PanelPreferences preferences; }
PanelPreferences panelPreferences() { return preferences; }
void panelConfigure(PanelPreferences value) { preferences = value; }

#if defined(PANEL_ENABLED) && PANEL_ENABLED
#include <Arduino.h>
#include <Wire.h>
#ifdef MAINBOARD_H743
#include "h743/board.h"
const char *panelKitTitle();
#endif
#include <U8g2lib.h>
#include "panel_input.h"
#include "panel_startup.h"

#ifndef PANEL_ENCODER_EDGES
#define PANEL_ENCODER_EDGES 4
#endif
#ifndef PANEL_ENCODER_DIRECTION
#define PANEL_ENCODER_DIRECTION 1
#endif
static_assert(PANEL_ENCODER_EDGES == 2 || PANEL_ENCODER_EDGES == 4, "Use 2 or 4 encoder edges per detent");
static_assert(PANEL_ENCODER_DIRECTION == 1 || PANEL_ENCODER_DIRECTION == -1, "Use encoder direction 1 or -1");

namespace {
#ifdef MAINBOARD_H743
constexpr uint32_t oledClock = Board::scl, oledData = Board::sda, encoderA = Board::encA, encoderB = Board::encB;
constexpr uint32_t pushPin = Board::push, confirmPin = Board::ok, backPin = Board::back;
uint32_t encoderBits() { return GPIOE->IDR & 3; }
#else
constexpr uint32_t oledClock = PB6, oledData = PB7, encoderA = PB8, encoderB = PB9;
constexpr uint32_t pushPin = PC0, confirmPin = PC1, backPin = PC2;
uint32_t encoderBits() { return (GPIOB->IDR >> 8) & 3; }
#endif
U8G2_SH1106_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
EncoderDecoder encoder(3, PANEL_ENCODER_EDGES);
volatile int32_t encoderPending = 0;
ButtonFilter push, confirm, back;
uint32_t pushes = 0, confirms = 0, backs = 0;
int32_t encoderPosition = 0;
enum class Page { Home, Root, Modes, Grooves, Cymbal, Crash, FootModes, FootRates, Bpm, Tap, Indicator, StopCrash, BackAction, StopDelay, StartCounter, CountBeats, Mixer, Volume, Pan, Output, Info, Inputs };
Page page = Page::Home;
int selection = 0, rootSelection = 0;
uint8_t oledAddress = 0;
bool dirty = true;
uint8_t volumeChannel = 0;
bool wireStarted = false;

void drawMessage(const char *title, const char *detail) {
    display.clearBuffer();
    display.setFont(u8g2_font_6x10_tf);
    display.drawStr(0,10,title);
    display.drawHLine(0,13,128);
    for (int row = 0; row < 4 && *detail; ++row) {
        char line[22] = {};
        uint32_t used = 0;
        while (*detail && used < 21) line[used++] = *detail++;
        display.drawStr(0,28 + row * 10,line);
    }
    display.sendBuffer();
}
struct OledBus {
    void wait(uint32_t ms) { delay(ms); }
    void begin() {
        if (wireStarted) Wire.end(); // STM32 Wire.end() requires an initialized handle.
        // Release the lines as open drain. A stuck SDA is clocked out before
        // enabling I2C; no pin is ever driven high against another device.
        pinMode(oledClock, OUTPUT_OPEN_DRAIN); pinMode(oledData, OUTPUT_OPEN_DRAIN);
        digitalWrite(oledClock,HIGH); digitalWrite(oledData,HIGH);
        delayMicroseconds(10);
        if (digitalRead(oledData) == LOW) {
            for (uint32_t i = 0; i < 9; ++i) {
                digitalWrite(oledClock,LOW); delayMicroseconds(5);
                digitalWrite(oledClock,HIGH); delayMicroseconds(5);
            }
        }
        // STOP condition with both lines released afterward.
        digitalWrite(oledClock,LOW); digitalWrite(oledData,LOW); delayMicroseconds(5);
        digitalWrite(oledClock,HIGH); delayMicroseconds(5);
        digitalWrite(oledData,HIGH); delayMicroseconds(5);
        Wire.setSCL(oledClock); Wire.setSDA(oledData); Wire.begin(); Wire.setClock(400000);
        wireStarted = true;
    }
    bool probe(uint8_t address) {
        Wire.beginTransmission(address);
        return Wire.endTransmission() == 0;
    }
    void initialize(uint8_t address) {
        display.setI2CAddress(address << 1);
        display.setBusClock(400000);
        display.begin();
        drawMessage("STOMPBOX " STOMPBOX_FIRMWARE_VERSION,"Starting...");
        Serial.print("PANEL OLED SH1106 at 0x"); Serial.println(address, HEX);
    }
};

void encoderIrq() {
    const int step = encoder.update(encoderBits()) * PANEL_ENCODER_DIRECTION;
    if ((step > 0 && encoderPending < 1024) || (step < 0 && encoderPending > -1024))
        encoderPending += step;
}
int itemCount() {
    if (page == Page::Modes) return static_cast<int>(PlayPattern::Count);
    if (page == Page::Grooves) return static_cast<int>(Groove::Count);
    if (page == Page::Cymbal) return 2;
    if (page == Page::Crash) return maxCrashInterval + 1;
    if (page == Page::FootModes) return static_cast<int>(FootMode::Count);
    if (page == Page::FootRates) return static_cast<int>(FootRate::Count);
    if (page == Page::Bpm) return 281; // 20..300 BPM
    if (page == Page::Indicator) return static_cast<int>(TempoIndicator::Count);
    if (page == Page::StopCrash) return 2;
    if (page == Page::BackAction) return static_cast<int>(HomeBackAction::Count);
    if (page == Page::StopDelay) return 10;
    if (page == Page::StartCounter) return 2;
    if (page == Page::CountBeats) return 16;
    if (page == Page::Mixer) return 13;
    if (page == Page::Volume) return 101;
    if (page == Page::Pan) return 201;
    if (page == Page::Output) return 2;
    if (page == Page::Info) return 12;
#ifdef MAINBOARD_H743
    return 19; // V1 has no analog loopback circuit.
#else
    return 20;
#endif
}
const char *menuTitle() {
    if (page == Page::Output) return "OUTPUT MODE";
    if (page == Page::Info) return "INFO";
    if (page == Page::Mixer) return "MIXER";
    if (page == Page::StartCounter) return "START COUNTER";
    if (page == Page::CountBeats) return "COUNT-IN BEATS";
    if (page == Page::BackAction) return "HOME BACK ACTION";
    if (page == Page::StopDelay) return "AUTO STOP DELAY";
    if (page == Page::Indicator) return "TEMPO INDICATOR";
    if (page == Page::StopCrash) return "CRASH ON STOP";
    if (page == Page::FootModes) return "FOOT MODE";
    if (page == Page::FootRates) return "FOOT RATE";
    if (page == Page::Bpm) return "TEMPO (QUARTER BPM)";
    if (page == Page::Modes) return "PLAY MODE";
    if (page == Page::Grooves) return "GROOVE";
    if (page == Page::Cymbal) return "GROOVE CYMBAL";
    if (page == Page::Crash) return "CRASH EVERY N HITS";
    return "STOMPBOX MENU";
}
const char *infoLine(int item) {
    static char version[32];
    switch (item) {
        case 0: return "FW: " STOMPBOX_FIRMWARE_VERSION;
        case 1:
            snprintf(version, sizeof(version), "SW: STM32duino %u.%u.%u", STM32_CORE_VERSION_MAJOR, STM32_CORE_VERSION_MINOR, STM32_CORE_VERSION_PATCH);
            return version;
        case 2: return "Platform STM32 " STOMPBOX_PLATFORM_VERSION;
        case 3: return "U8g2: " STOMPBOX_OLED_LIBRARY_VERSION;
#ifdef MAINBOARD_H743
        case 4: return "WeAct STM32H743VI";
#else
        case 4: return "WeAct STM32F405RG";
#endif
        case 5: return "DAC: PCM5102A I2S";
        case 6: return "Piezo: LM393 DO";
        case 7: return "OLED cfg: SH1106";
        case 8: return "Encoder: EC11 + keys";
        case 9: return "Audio: 48kHz PCM16";
        case 10: return "Samples: mono x5";
        default:
            snprintf(version, sizeof(version), "Settings: v%lu / 64B", static_cast<unsigned long>(SettingsCodec::version));
            return version;
    }
}
const char *itemName(int item) {
    if (page == Page::Info) return infoLine(item);
    if (page == Page::Output) return item == 0 ? "Mono" : "Stereo";
    if (page == Page::Mixer) return volumeName(item < 7 ? item : item - 7);
    if (page == Page::StartCounter) return item == 0 ? "Off" : "On (hihat)";
    if (page == Page::CountBeats) {
        static char label[16];
        snprintf(label, sizeof(label), "%d %s", item + 1, item == 0 ? "beat" : "beats");
        return label;
    }
    if (page == Page::BackAction) {
        constexpr const char *names[] = {"Tempo reset", "None", "Groove menu", "Input test"};
        return names[item];
    }
    if (page == Page::StopDelay) {
        static char label[16];
        snprintf(label, sizeof(label), "%d %s", item + 1, item == 0 ? "second" : "seconds");
        return label;
    }
    if (page == Page::Indicator) return item == 0 ? "Circle" : item == 1 ? "Line | / -" : "Off";
    if (page == Page::StopCrash) return item == 0 ? "Off" : "On";
    if (page == Page::FootModes) return footModeName(static_cast<FootMode>(item));
    if (page == Page::FootRates) return footRateName(static_cast<FootRate>(item));
    if (page == Page::Bpm) {
        static char bpmLabel[16];
        snprintf(bpmLabel, sizeof(bpmLabel), "%d BPM", item + 20);
        return bpmLabel;
    }
    if (page == Page::Modes) return patternName(static_cast<PlayPattern>(item));
    if (page == Page::Grooves) return grooveDefinition(static_cast<Groove>(item)).name;
    if (page == Page::Cymbal) return item == 0 ? "Hihat" : "Ride";
    if (page == Page::Crash) {
        static char label[24];
        if (item == 0) return "Off";
        snprintf(label, sizeof(label), "Every %d %s", item, item == 1 ? "hit" : "hits");
        return label;
    }
    constexpr const char *root[] = {"Play mode", "Groove", "Hihat / Ride", "Crash every", "Foot mode", "Foot rate", "BPM", "Tap tempo", "Tempo indicator", "Crash on stop", "Home BACK", "Auto stop delay", "Start counter", "Count-in beats", "Mixer", "Save settings", "Input test", "Output mode", "Info", "LIVE / LATENCY"};
    return root[item];
}
bool activeItem(int item, const PanelStatus &s) {
    if (page == Page::Output) return item == static_cast<int>(s.routing.mode);
    if (page == Page::StartCounter) return item == (s.clock.startCounter ? 1 : 0);
    if (page == Page::CountBeats) return item + 1 == s.clock.countBeats;
    if (page == Page::BackAction) return item == static_cast<int>(preferences.back);
    if (page == Page::StopDelay) return item + 1 == s.clock.stopDelaySeconds;
    if (page == Page::Indicator) return item == static_cast<int>(preferences.indicator);
    if (page == Page::StopCrash) return item == (s.clock.crashOnStop ? 1 : 0);
    if (page == Page::FootModes) return item == static_cast<int>(s.clock.mode);
    if (page == Page::FootRates) return item == static_cast<int>(s.clock.rate);
    if (page == Page::Bpm) return item + 20 == s.clock.bpm;
    if (page == Page::Modes) return item == static_cast<int>(s.pattern);
    if (page == Page::Grooves) return item == static_cast<int>(s.groove.groove);
    if (page == Page::Cymbal) return item == static_cast<int>(s.groove.cymbal);
    if (page == Page::Crash) return item == s.groove.crashEvery;
    return false;
}
void render(const PanelStatus &s) {
    display.clearBuffer();
    display.setFont(u8g2_font_6x10_tf);
    char line[32];
    if (page == Page::Home) {
#ifdef MAINBOARD_H743
        display.drawStr(0, 10, panelKitTitle());
#else
        display.drawStr(0, 10, s.live ? "STOMPBOX   LIVE" : "STOMPBOX   LATENCY");
#endif
        display.drawHLine(0, 13, 128);
        if (s.pattern == PlayPattern::Groove) {
            const auto groove = grooveDefinition(s.groove.groove);
            display.setFont(u8g2_font_5x7_tf);
            snprintf(line, sizeof(line), "%s %s", groove.name, s.groove.cymbal == Cymbal::Hihat ? "HH" : "Ride");
            display.drawStr(0, 22, line);
            snprintf(line, sizeof(line), "%s %s", footModeName(s.clock.mode), footRateName(s.clock.rate));
            display.drawStr(0, 32, line);
            const char *state = s.stopArmed ? "TAP TO STOP" : s.running ? "PLAY" : "STOP";
            if (s.awaitingTempo && s.nextCountEnabled)
                snprintf(line, sizeof(line), "COUNT %u/%u LEARN", s.countPosition, s.clock.countBeats);
            else if (s.awaitingTempo) snprintf(line, sizeof(line), "-- BPM LEARN TEMPO");
            else if (s.counting) snprintf(line, sizeof(line), "%u BPM COUNT %u/%u", s.clock.bpm, s.countPosition, s.clock.countBeats);
            else snprintf(line, sizeof(line), "%u BPM %s", s.clock.bpm, s.clock.mode == FootMode::Manual ? "STEP" : state);
            display.drawStr(0, 42, line);
            snprintf(line, sizeof(line), "Next:%lu/%u Crash:%u", static_cast<unsigned long>(s.phase % groove.steps + 1), groove.steps, s.groove.crashEvery);
            display.drawStr(0, 52, line);
            if (s.awaitingTempo || s.counting)
                display.drawStr(0, 62, s.nextCountEnabled ? "Next count-in:ON" : "Next count-in:OFF");
            else display.drawStr(0, 62, s.clock.crashOnStop ? "Stop crash:on" : "Stop crash:off");
        } else {
            display.drawStr(0, 27, patternName(s.pattern));
            snprintf(line, sizeof(line), "K:%c S:%c Hits:%lu", s.voices & 1 ? '*' : '-',
                     s.voices & 2 ? '*' : '-', static_cast<unsigned long>(s.hits));
            display.drawStr(0, 40, line);
            if (s.live) snprintf(line, sizeof(line), "Drops:%lu", static_cast<unsigned long>(s.drops));
            else snprintf(line, sizeof(line), "%s %lu us", s.ready ? "READY" : "WAIT", static_cast<unsigned long>(s.latencyUs));
            display.drawStr(0, 51, line);
        }

    } else if (page == Page::Volume || page == Page::Pan) {
        snprintf(line, sizeof(line), "%s%s", volumeName(volumeChannel), page == Page::Pan ? " pan" : "");
        display.drawStr(0, 10, line);
        display.setFont(u8g2_font_10x20_tf);
        if (page == Page::Volume) snprintf(line, sizeof(line), "%d %%", selection);
        else if (selection == 100) snprintf(line, sizeof(line), "Center");
        else snprintf(line, sizeof(line), "%c %d", selection < 100 ? 'L' : 'R', selection < 100 ? 100 - selection : selection - 100);
        display.drawStr(0, 37, line);
        display.drawFrame(0, 47, 128, 10);
        if (page == Page::Volume) display.drawBox(2, 49, selection * 124 / 100, 6);
        else {
            display.drawVLine(64, 46, 12);
            display.drawBox(2 + selection * 121 / 200, 49, 3, 6);
        }
    } else if (page == Page::Tap) {
        display.drawStr(0, 10, "TAP TEMPO");
        display.drawStr(0, 25, "Tap quarter notes");
        snprintf(line, sizeof(line), "%u BPM  gaps:%lu", s.clock.bpm, static_cast<unsigned long>(s.tapIntervals));
        display.drawStr(0, 40, line);
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(0, 53, "Piezo or serial t");

    } else if (page != Page::Inputs) {
        display.drawStr(0, 9, menuTitle());
        if (page == Page::Info) display.setFont(u8g2_font_5x7_tf);
        const int top = selection >= 5 ? selection - 4 : 0;
        for (int row = 0; row < 5 && top + row < itemCount(); ++row) {
            const int item = top + row, y = 21 + row * 10;
            if (item == selection) {
                display.drawBox(0, y - 8, 128, 10);
                display.setDrawColor(0);
            }
            display.drawStr(2, y, activeItem(item, s) ? "*" : " ");
            if (page == Page::Mixer) {
                if (item < 7) snprintf(line, sizeof(line), "%s %u%%", volumeName(item), s.volumes.percent[item]);
                else {
                    const int pan = s.routing.pan[item - 7];
                    if (!pan) snprintf(line, sizeof(line), "%s pan C", volumeName(item - 7));
                    else snprintf(line, sizeof(line), "%s pan %c%d", volumeName(item - 7), pan < 0 ? 'L' : 'R', pan < 0 ? -pan : pan);
                }
                display.drawStr(10, y, line);
            } else display.drawStr(10, y, itemName(item));
            display.setDrawColor(1);
        }

    } else {
        display.drawStr(0, 9, "INPUT TEST");
        snprintf(line, sizeof(line), "A:%d B:%d Pos:%ld", digitalRead(encoderA), digitalRead(encoderB), static_cast<long>(encoderPosition));
        display.drawStr(0, 22, line);
        snprintf(line, sizeof(line), "P:%d C:%d B:%d", digitalRead(pushPin), digitalRead(confirmPin), digitalRead(backPin));
        display.drawStr(0, 34, line);
        snprintf(line, sizeof(line), "Press:%lu %lu %lu", static_cast<unsigned long>(pushes),
                 static_cast<unsigned long>(confirms), static_cast<unsigned long>(backs));
        display.drawStr(0, 46, line);

    }
    if (s.settingsError || s.settingsPending) {
        display.setFont(u8g2_font_5x7_tf);
        display.drawStr(109, 9, s.settingsError ? "!" : "*");
    }
    // Header content ends before x=114; the indicator is shared by all pages.
    if (preferences.indicator == TempoIndicator::Circle) {
        if (s.beatOn) display.drawDisc(121, 5, 4);
        else display.drawCircle(121, 5, 4);
    } else if (preferences.indicator == TempoIndicator::Line) {
        if (s.beatOn) display.drawVLine(121, 1, 9);
        else display.drawHLine(117, 5, 9);
    }
    display.sendBuffer(); // Main thread only; audio/encoder IRQs stay enabled.
}
}

void panelBegin() {
    pinMode(encoderA, INPUT_PULLUP); pinMode(encoderB, INPUT_PULLUP);
    pinMode(pushPin, INPUT_PULLUP); pinMode(confirmPin, INPUT_PULLUP); pinMode(backPin, INPUT_PULLUP);
    encoder = EncoderDecoder(encoderBits(), PANEL_ENCODER_EDGES);
#ifndef MAINBOARD_H743
    attachInterrupt(digitalPinToInterrupt(encoderA), encoderIrq, CHANGE);
    attachInterrupt(digitalPinToInterrupt(encoderB), encoderIrq, CHANGE);
    // B8/B9 are EXTI8/9: do not use B1, which would collide with piezo A1.
    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 4, 0);
#endif
    OledBus bus;
    oledAddress = startColdOled(bus);
    if (!oledAddress) Serial.println("PANEL OLED unavailable, retrying in background");
}

#ifdef MAINBOARD_H743
// PE1 shares EXTI1 with PA1. Sample both quadrature inputs once per DMA half.
void panelEncoderTick() { encoderIrq(); }
#endif


void panelMessage(const char *title, const char *detail) {
    if (oledAddress) drawMessage(title,detail);
}

PanelAction panelPoll(const PanelStatus &status, bool allowDisplay) {
    PanelAction action;
    if (page == Page::Tap && !status.learning) { page = Page::Home; dirty = true; }
    const uint32_t now = millis();
    static uint32_t lastOledProbe = 0;
    if (!oledAddress && allowDisplay && now - lastOledProbe >= 2000) {
        lastOledProbe = now;
        OledBus bus;
        bus.begin();
        for (uint8_t address = 0x3C; address <= 0x3D; ++address) {
            if (bus.probe(address)) {
                bus.initialize(address);
                oledAddress = address;
                dirty = true;
                break;
            }
        }
    }
    noInterrupts();
    const int32_t steps = encoderPending;
    encoderPending = 0;
    interrupts();
    if (steps) {
        encoderPosition += steps;
        Serial.print("PANEL encoder steps="); Serial.print(steps);
        Serial.print(" position="); Serial.println(encoderPosition);
        if (page == Page::Home) { page = Page::Root; selection = 0; }
        if (page == Page::Volume || page == Page::Pan) {
            selection += steps;
            if (selection < 0) selection = 0;
            const int limit = page == Page::Pan ? 200 : 100;
            if (selection > limit) selection = limit;
            action.type = page == Page::Pan ? PanelActionType::ApplyPan : PanelActionType::ApplyVolume;
            action.volumeChannel = volumeChannel;
            action.volumePercent = selection;
            action.pan = page == Page::Pan ? selection - 100 : 0;
        } else if (page != Page::Inputs && page != Page::Tap) selection = ((selection + steps) % itemCount() + itemCount()) % itemCount();
        dirty = true;
    }
    const bool p = push.update(digitalRead(pushPin) == LOW, now);
    const bool c = confirm.update(digitalRead(confirmPin) == LOW, now);
    const bool b = back.update(digitalRead(backPin) == LOW, now);
    if (p) { ++pushes; Serial.println("PANEL PSH pressed"); }
    if (c) { ++confirms; Serial.println("PANEL CON pressed"); }
    if (b) { ++backs; Serial.println("PANEL BAK pressed"); }
    if (b) {
        if (page == Page::Tap) { action.type = PanelActionType::FinishTap; page = Page::Home; }
        else if (page == Page::Home) {
            if (preferences.back == HomeBackAction::TempoReset) action.type = PanelActionType::HomeTempoReset;
            else if (preferences.back == HomeBackAction::InputTest) page = Page::Inputs;
            else if (preferences.back == HomeBackAction::GrooveMenu) {
                page = Page::Grooves; rootSelection = 1;
                selection = static_cast<int>(status.groove.groove);
            }
        }
        else if (page == Page::Volume || page == Page::Pan) { selection = volumeChannel + (page == Page::Pan ? 7 : 0); page = Page::Mixer; }
        else if (page == Page::Root || page == Page::Inputs) page = Page::Home;
        else { page = Page::Root; selection = rootSelection; }
        dirty = true;
    }
    else if (p || c) {
        action.groove = status.groove;
        action.clock = status.clock;
        if (page == Page::Home) { page = Page::Root; selection = 0; }
        else if (page == Page::Root) {
            rootSelection = selection;
            if (selection == 0) { page = Page::Modes; selection = static_cast<int>(status.pattern); }
            else if (selection == 1) { page = Page::Grooves; selection = static_cast<int>(status.groove.groove); }
            else if (selection == 2) { page = Page::Cymbal; selection = static_cast<int>(status.groove.cymbal); }
            else if (selection == 3) {
                page = Page::Crash; selection = status.groove.crashEvery;
            } else if (selection == 4) { page = Page::FootModes; selection = static_cast<int>(status.clock.mode); }
            else if (selection == 5) { page = Page::FootRates; selection = static_cast<int>(status.clock.rate); }
            else if (selection == 6) { page = Page::Bpm; selection = status.clock.bpm - 20; }
            else if (selection == 7) { page = Page::Tap; action.type = PanelActionType::BeginTap; }
            else if (selection == 8) { page = Page::Indicator; selection = static_cast<int>(preferences.indicator); }
            else if (selection == 9) { page = Page::StopCrash; selection = status.clock.crashOnStop ? 1 : 0; }
            else if (selection == 10) { page = Page::BackAction; selection = static_cast<int>(preferences.back); }
            else if (selection == 11) { page = Page::StopDelay; selection = status.clock.stopDelaySeconds - 1; }
            else if (selection == 12) { page = Page::StartCounter; selection = status.clock.startCounter ? 1 : 0; }
            else if (selection == 13) { page = Page::CountBeats; selection = status.clock.countBeats - 1; }
            else if (selection == 14) { page = Page::Mixer; selection = 0; }
            else if (selection == 15) { action.type = PanelActionType::SaveSettings; page = Page::Home; }
            else if (selection == 16) page = Page::Inputs;
            else if (selection == 17) { page = Page::Output; selection = static_cast<int>(status.routing.mode); }
            else if (selection == 18) { page = Page::Info; selection = 0; }
            else { action.type = PanelActionType::ToggleRunMode; page = Page::Home; }
        } else if (page == Page::Mixer) {
            const bool pan = selection >= 7;
            volumeChannel = pan ? selection - 7 : selection;
            page = pan ? Page::Pan : Page::Volume;
            selection = pan ? status.routing.pan[volumeChannel] + 100 : status.volumes.percent[volumeChannel];
        } else if (page == Page::Volume || page == Page::Pan) {
            selection = volumeChannel + (page == Page::Pan ? 7 : 0);
            page = Page::Mixer;
        } else if (page == Page::Output) {
            action.type = PanelActionType::ApplyOutputMode;
            action.outputMode = static_cast<OutputMode>(selection);
            page = Page::Home;
        } else if (page == Page::StartCounter) {
            action.type = PanelActionType::ApplyStartCounter;
            action.clock.startCounter = selection != 0;
            page = Page::Home;
        } else if (page == Page::CountBeats) {
            action.type = PanelActionType::ApplyCountBeats;
            action.clock.countBeats = selection + 1;
            page = Page::Home;
        } else if (page == Page::BackAction) {
            preferences.back = static_cast<HomeBackAction>(selection);
            page = Page::Home;
        } else if (page == Page::StopDelay) {
            action.type = PanelActionType::ApplyStopDelay;
            action.clock.stopDelaySeconds = selection + 1;
            page = Page::Home;
        } else if (page == Page::Indicator) {
            preferences.indicator = static_cast<TempoIndicator>(selection);
            page = Page::Home;
        } else if (page == Page::StopCrash) {
            action.type = PanelActionType::ApplyStopCrash;
            action.clock.crashOnStop = selection != 0;
            page = Page::Home;
        } else if (page == Page::FootModes) {
            action.type = PanelActionType::ApplyFootMode;
            action.clock.mode = static_cast<FootMode>(selection);
            page = Page::Home;
        } else if (page == Page::FootRates) {
            action.type = PanelActionType::ApplyFootRate;
            action.clock.rate = static_cast<FootRate>(selection);
            page = Page::Home;
        } else if (page == Page::Bpm) {
            action.type = PanelActionType::ApplyBpm;
            action.clock.bpm = selection + 20;
            page = Page::Home;
        } else if (page == Page::Tap) {
            action.type = PanelActionType::FinishTap;
            page = Page::Home;
        } else if (page == Page::Modes) {
            action.type = PanelActionType::ApplyPattern;
            action.pattern = static_cast<PlayPattern>(selection);
            page = Page::Home;
        } else if (page == Page::Grooves) {
            action.type = PanelActionType::ApplyGroove;
            action.groove.groove = static_cast<Groove>(selection);
            page = Page::Home;
        } else if (page == Page::Cymbal) {
            action.type = PanelActionType::ApplyCymbal;
            action.groove.cymbal = static_cast<Cymbal>(selection);
            page = Page::Home;
        } else if (page == Page::Crash) {
            action.type = PanelActionType::ApplyCrash;
            action.groove.crashEvery = selection;
            page = Page::Home;
        }
        dirty = true;
    }
    static uint32_t lastDraw = 0;
    static bool drawnBeat = false;
    if (preferences.indicator != TempoIndicator::Off && status.beatOn != drawnBeat) dirty = true;
    if (oledAddress && allowDisplay && ((dirty && now - lastDraw >= 30) || now - lastDraw >= 250)) {
        lastDraw = now;
        render(status);
        drawnBeat = status.beatOn;
        dirty = false;
    }
    return action;
}

#else
void panelBegin() {}
void panelMessage(const char *, const char *) {}
PanelAction panelPoll(const PanelStatus &, bool) { return {}; }
#endif
