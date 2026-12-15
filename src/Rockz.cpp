// Rockz.cpp - a bright amp-in-a-box plus a clean boost, for standalone MPCs.
//
// SPDX-License-Identifier: MIT
//
// DSP in src/rock_engine.h, parameters in src/rock_params.h, programs in src/rock_map.h.
// No host calls and no threads. prepare()/reset() only raise a flag.

#include "mpc_plugin.h"
#include "gc_preset_report.h"
#include "rock_engine.h"
#include "rock_map.h"
#include "rock_params.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace rk;

class Rockz : public mpc::Plugin
{
public:
    Rockz() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        auto pot = [&](const char* id, const char* name, int idx) { addParam(floatParam(id, name, 0.0f, 100.0f, kDef[idx], "", 1)); };
        auto sw = [&](const char* id, const char* name, int idx) { addParam(boolParam(id, name, kDef[idx] >= 0.5f)); };
        pot("vol", "Vol", kVol);
        pot("boost", "Boost", kBoost);
        pot("tone", "Tone", kTone);
        pot("drive", "Drive", kDrive);
        sw("booston", "Boost On", kBoostOn);
        sw("rock", "Rock", kRockOn);
        addParam(floatParam("input", "Input", -24.0f, 12.0f, kDef[kInput], "dB", 1));
        pot("tight", "Tight", kTight);
        addParam(choiceParam("speaker", "Speaker", { "Off", "Bright", "Closed" }, (int)kDef[kSpeaker]));
        pot("mix", "Mix", kMix);
        pot("b_sag", "Sag", kBSag);
        pot("b_bias", "Bias", kBBias);
        pot("b_bright", "Bright", kBBright);
        pot("b_scoop", "Scoop", kBScoop);
        pot("b_gate", "Gate", kBGate);
        pot("b_nfb", "Nfb", kBNfb);
        addParam(choiceParam("b_voice", "Voice", { "Stock", "Hard", "Soft" }, 0));
        addParam(boolParam("b_bend", "Bend", false));
        if (numParams() != kNumParams) mpc::log("Rockz: parameter count mismatch");
        addPrograms();
    }

    void prepare(double sampleRate, int) override
    {
        pendingFs_.store(sampleRate > 1000.0 ? sampleRate : 48000.0, std::memory_order_release);
        resetPending_.store(true, std::memory_order_release);
    }
    void reset() override { resetPending_.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override
    {
        const double newFs = pendingFs_.exchange(0.0, std::memory_order_acq_rel);
        if (newFs > 0.0) { engine_.prepare((float)newFs); resetPending_.store(true); }
        float v[kNumParams];
        for (int i = 0; i < kNumParams; ++i) v[i] = param(i).toPlain(getNormalised(i));
        engine_.set(toSettings(v));
        if (resetPending_.exchange(false, std::memory_order_acq_rel)) engine_.reset();
        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 ? ctx.inputs[1] : ctx.inputs[0];
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        engine_.process(inL, inR, outL, outR, ctx.numFrames);
    }

    bool formatValue(int index, float v, std::string& out) override
    {
        char buf[40];
        switch (index)
        {
            case kVol: case kBoost: case kTone: case kDrive: case kTight: case kMix:
            {
                const int mins = (int)std::lround(std::clamp(v, 0.0f, 100.0f) * 6.0f);
                int h = 7 + mins / 60;
                const int m = mins % 60;
                if (h > 12) h -= 12;
                std::snprintf(buf, sizeof buf, "%d:%02d", h, m);
                out = buf; return true;
            }
            case kBSag: case kBBias: case kBBright: case kBScoop: case kBGate: case kBNfb:
                if (v < 0.5f) { out = "Off"; return true; }
                std::snprintf(buf, sizeof buf, "%d %%", (int)std::lround(v)); out = buf; return true;
            case kInput:
                std::snprintf(buf, sizeof buf, "%+.1f dB", (double)v); out = buf; return true;
            default: break;
        }
        return false;
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "Rockz";
        i.vendor = "GreasyCratez";
        i.uniqueId = MPC_FOURCC('R', 'c', 'k', 'z');
        i.version = 1000;
        i.isInstrument = false;
        i.numInputs = 2;
        i.numOutputs = 2;
        i.sendsMidi = false;
        i.wantsMidi = false;
        i.tailSamples = 0;
        return i;
    }

    void addPrograms()
    {
        for (const ProgDef& pd : programs())
        {
            std::vector<float> v((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) v[(size_t)i] = param(i).def;
            for (const KV& x : pd.kv) v[(size_t)x.p] = x.v;
            addProgram(pd.name, v);
        }
    }

    rkz::Engine engine_;
    std::atomic<double> pendingFs_{ 0.0 };
    std::atomic<bool> resetPending_{ true };
};

GC_PLUGIN_ENTRY(Rockz)
