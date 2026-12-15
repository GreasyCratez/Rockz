// rock_map.h - defaults, settings map, factory programs.
//
// SPDX-License-Identifier: MIT
// The maker's sheet starts Drive around 1:00, Tone around 2:00, Volume around 9:00, Boost around 11:00.

#pragma once

#include "rock_engine.h"
#include "rock_params.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace rk {

constexpr float oc(float h) { return (h - 7.0f) * 10.0f; }

constexpr float kDef[kNumParams] = {
    19,                          // Vol, trimmed so Init sits near bypass (the sheet's 9:00 was too hot here)
    40,                          // Boost 11:00
    72,                          // Tone ~2:00, the bright side
    60,                          // Drive 1:00
    1, 1,                        // both footswitches on, so program 0 is a working pedal
    0, 0, 1, 100,                // Input 0 dB, Tight open, Speaker Bright, Mix 100%
    0, 0, 0, 0, 0, 0, 0, 0
};

inline rkz::Settings toSettings(const float* v)
{
    auto pot = [&](int k) { return std::clamp(v[k] / 100.0f, 0.0f, 1.0f); };
    auto i = [&](int k) { return (int)std::lround(v[k]); };
    rkz::Settings s;
    s.vol = pot(kVol); s.boost = pot(kBoost); s.tone = pot(kTone); s.drive = pot(kDrive);
    s.boostOn = v[kBoostOn] >= 0.5f;
    s.rockOn = v[kRockOn] >= 0.5f;
    s.inputDb = v[kInput];
    s.tight = pot(kTight);
    s.speaker = std::clamp(i(kSpeaker), 0, 2);
    s.mix = pot(kMix);
    s.bend = v[kBend] >= 0.5f;
    s.bSag = pot(kBSag); s.bBias = pot(kBBias); s.bBright = pot(kBBright); s.bScoop = pot(kBScoop);
    s.bGate = pot(kBGate); s.bNfb = pot(kBNfb); s.bVoice = std::clamp(i(kBVoice), 0, 2);
    return s;
}

struct KV { int p; float v; };
struct ProgDef { const char* name; std::initializer_list<KV> kv; };

inline const std::initializer_list<ProgDef>& programs()
{
    static const std::initializer_list<ProgDef> p = {
        { "Init", {} },
        { "Bright Stack", { { kVol, 24 }, { kTone, oc(15) }, { kDrive, oc(13) }, { kBoostOn, 0 }, { kSpeaker, 1 } } },
        { "Solo", { { kVol, 12 }, { kBoost, oc(13) }, { kDrive, oc(14) }, { kTone, oc(14.5f) } } },
        { "Loud Clean", { { kBoost, 28 }, { kRockOn, 0 }, { kBoostOn, 1 }, { kVol, 40 } } },
        { "Edge", { { kVol, 34 }, { kDrive, oc(9) }, { kTone, oc(14) }, { kBoostOn, 0 } } },
        { "Everything Up", { { kVol, 12 }, { kDrive, oc(17) }, { kTone, oc(14) }, { kBoost, oc(12) } } },
        { "Closed Cab", { { kVol, 26 }, { kSpeaker, 2 }, { kTone, oc(12) }, { kDrive, oc(13) }, { kBoostOn, 0 } } },
        { "Bare Pedal", { { kVol, 20 }, { kSpeaker, 0 }, { kTone, oc(13) }, { kDrive, oc(12) }, { kBoostOn, 0 } } },
        { "Drum Smash", { { kVol, 42 }, { kDrive, oc(11) }, { kTone, oc(15) }, { kMix, 50 }, { kInput, -2 }, { kTight, 30 }, { kBoostOn, 0 } } },
        { "Bass Tight", { { kVol, 26 }, { kTight, 72 }, { kDrive, oc(12) }, { kTone, oc(13) }, { kBoost, oc(10) } } },
        { "Chime", { { kVol, 30 }, { kDrive, oc(10) }, { kTone, oc(16) }, { kBoostOn, 0 }, { kSpeaker, 1 } } },
        { "Bent: Sagged Rails", { { kVol, 30 }, { kBend, 1 }, { kBSag, 75 }, { kDrive, oc(14) }, { kBoostOn, 0 } } },
        { "Bent: Hot Presence", { { kVol, 22 }, { kBend, 1 }, { kBBright, 80 }, { kTone, oc(15) }, { kDrive, oc(13) }, { kBoostOn, 0 } } },
        { "Bent: Hard Pair", { { kVol, 42 }, { kBend, 1 }, { kBVoice, 1 }, { kDrive, oc(15) }, { kBoostOn, 0 } } },
        { "Bent: Scooped", { { kVol, 28 }, { kBend, 1 }, { kBScoop, 70 }, { kBNfb, 40 }, { kTone, oc(14) }, { kBoostOn, 0 } } },
    };
    return p;
}

}  // namespace rk
