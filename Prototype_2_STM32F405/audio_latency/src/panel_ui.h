#pragma once
#include <stdint.h>
#include "play_pattern.h"
#include "grooves.h"
#include "groove_clock.h"
#include "volume.h"

enum class TempoIndicator : uint8_t { Circle, Line, Off, Count };
enum class HomeBackAction : uint8_t { TempoReset, None, GrooveMenu, InputTest, Count };
struct PanelPreferences {
    TempoIndicator indicator = TempoIndicator::Circle;
    HomeBackAction back = HomeBackAction::TempoReset;
};

struct PanelStatus {
    PlayPattern pattern;
    bool live, ready;
    uint32_t voices, hits, drops, nextMask, latencyUs;
    GrooveSettings groove;
    uint32_t phase;
    ClockSettings clock;
    bool running, stopArmed, learning;
    uint32_t tapIntervals;
    bool beatOn;
    bool awaitingTempo;
    bool counting;
    uint8_t countPosition;
    bool nextCountEnabled;
    VolumeSettings volumes;
    bool settingsPending, settingsError;
    RoutingSettings routing;
};
enum class PanelActionType { None, ApplyPattern, ApplyGroove, ApplyCymbal, ApplyCrash, ToggleRunMode,
                             ApplyFootMode, ApplyFootRate, ApplyBpm, BeginTap, FinishTap, ApplyStopCrash,
                             ResetTempo, ApplyStopDelay, ApplyStartCounter, ApplyCountBeats, HomeTempoReset,
                             ApplyVolume, SaveSettings, ApplyOutputMode, ApplyPan };
struct PanelAction {
    PanelActionType type = PanelActionType::None;
    PlayPattern pattern = PlayPattern::Alternating;
    GrooveSettings groove;
    ClockSettings clock;
    uint8_t volumeChannel = 0, volumePercent = 100;
    OutputMode outputMode = OutputMode::Mono;
    int8_t pan = 0;
};
void panelBegin();
PanelAction panelPoll(const PanelStatus &status, bool allowDisplay);
PanelPreferences panelPreferences();
void panelConfigure(PanelPreferences preferences);
void panelMessage(const char *title, const char *detail);
