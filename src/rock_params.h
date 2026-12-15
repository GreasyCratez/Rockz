// rock_params.h - Rockz parameter list.
//
// SPDX-License-Identifier: MIT
//
// PARAMETER ORDER IS FROZEN once released. Only ever append.
// Pots are 0..100, shown in o'clock (7:00 = 0, 5:00 = 100).
// Parameter 0 is the distortion Volume. The host may nudge it; a nudge only changes level.

#pragma once

namespace rk {

enum P
{
    kVol,                                   // distortion output level
    kBoost,                                 // the clean boost after the distortion, unity to loud
    kTone,                                  // treble. The bright version lives up around 2:00
    kDrive,                                 // how hard the three gain stages clip
    kBoostOn,                               // left footswitch
    kRockOn,                                // right footswitch
    // --- ours ----------------------------------------------------------------------------------------------------
    kInput,
    kTight,                                 // bass cut in front of the gain, for bass and drums
    kSpeaker,                               // 0 off (the bare pedal), 1 bright open cab, 2 closed cab
    kMix,
    // --- BENT ----------------------------------------------------------------------------------------------------
    kBSag, kBBias, kBBright, kBScoop, kBGate, kBNfb, kBVoice, kBend,
    kNumParams
};

}  // namespace rk
