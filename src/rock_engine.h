// rock_engine.h - Rockz: three soft-clipping gain stages, a treble tone stack, then a loud clean boost.
//
// SPDX-License-Identifier: MIT
//
// Modelled on the two-footswitch rock pedal: a dimed non-master-volume British amp in front of a
// high-headroom boost. The published clone notes (three MOSFET stages, a treble blend, the boost
// after the distortion) are the topology. Every gain, corner and clip curve below is our reading,
// voiced for the bright end of that pedal: the manual's starting Tone is about 2:00, and the stock
// voice keeps the presence shelf that makes the top end chime.
//
//   in -> input trim
//      -> if Rock is on:
//            tight high-pass -> three asymmetric soft-clip stages (2x oversampled)
//            -> treble blend + a low-pass that opens as Tone goes up
//            -> speaker filter (ours: Off / Bright / Closed) -> Volume
//         else: the trimmed input
//      -> if Boost is on: a clean gain with a little grit in the last part of the knob
//      -> Mix with a latency-matched dry -> both footswitches off is the raw input (true bypass)
//
// The two channels are the same circuit, so a centred input stays centred. Bend off forces every
// bend term to zero and the stock path does not read them.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rkz {

constexpr float kPi = 3.14159265f;
constexpr int kHbOdd = 24;
constexpr int kHbHalf = 23;
constexpr int kLatency = 23;

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float coef(float sec, float fs) { return 1.0f - std::exp(-1.0f / (sec * fs)); }

struct Settings
{
    float vol = 0.2f, boost = 0.4f, tone = 0.7f, drive = 0.6f;
    float inputDb = 0, tight = 0, mix = 1;
    int speaker = 1;
    bool boostOn = true, rockOn = true, bend = false;
    float bSag = 0, bBias = 0, bBright = 0, bScoop = 0, bGate = 0, bNfb = 0;
    int bVoice = 0;
};

struct Pole
{
    float a = 1, z = 0;
    void set(float fc, float fs)
    {
        fc = clampf(fc, 5.0f, 0.45f * fs);
        a = 1.0f - std::exp(-2.0f * kPi * fc / fs);
    }
    float lp(float x) { z += a * (x - z); return z; }
    float hp(float x) { return x - lp(x); }
    void clear() { z = 0; }
};

struct HalfBand
{
    float c[kHbOdd] = {};
    HalfBand()
    {
        auto i0 = [](double x) {
            double s = 1.0, t = 1.0;
            for (int k = 1; k < 30; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; }
            return s;
        };
        const double beta = 8.0;
        double sum = 0.0;
        for (int i = 0; i < kHbOdd; ++i)
        {
            const int k = 2 * i - kHbHalf;
            const double r = (double)k / (double)kHbHalf;
            const double w = i0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / i0(beta);
            const double h = std::sin(3.14159265358979 * k / 2.0) / (3.14159265358979 * k) * w;
            c[i] = (float)h;
            sum += h;
        }
        for (float& x : c) x = (float)(x * (0.5 / sum));
    }
};

inline const HalfBand& halfBand() { static const HalfBand hb; return hb; }

struct Upsampler
{
    float hist[2 * kHbOdd] = {};
    int pos = 0;
    void reset() { std::fill(hist, hist + 2 * kHbOdd, 0.0f); pos = 0; }
    void push(float x, float& y0, float& y1)
    {
        pos = pos == 0 ? kHbOdd - 1 : pos - 1;
        hist[pos] = x; hist[pos + kHbOdd] = x;
        const float* h = hist + pos;
        const float* c = halfBand().c;
        float acc = 0.0f;
        for (int i = 0; i < kHbOdd; ++i) acc += c[i] * h[i];
        y0 = 2.0f * acc;
        y1 = h[11];
    }
};

struct Downsampler
{
    float ev[2 * kHbOdd] = {};
    float od[26] = {};
    int pe = 0, po = 0;
    void reset() { std::fill(ev, ev + 2 * kHbOdd, 0.0f); std::fill(od, od + 26, 0.0f); pe = po = 0; }
    float push(float w0, float w1)
    {
        pe = pe == 0 ? kHbOdd - 1 : pe - 1;
        ev[pe] = w0; ev[pe + kHbOdd] = w0;
        const float* e = ev + pe;
        const float* c = halfBand().c;
        float acc = 0.0f;
        for (int i = 0; i < kHbOdd; ++i) acc += c[i] * e[i];
        po = po == 0 ? 12 : po - 1;
        od[po] = w1; od[po + 13] = w1;
        return acc + 0.5f * od[po + 12];
    }
};

struct Chan
{
    Upsampler up;
    Downsampler down;
    Pole inHp, c1, c2, c3, br1, br2, br3;
    Pole toneLo, toneHi, toneAir, spHp, spLp, spBand, scoop, scoopLo, sagLp, dc;
    float s3z = 0, preDc = 0;
    float dry[32] = {};
    int dr = 0;
    void clear()
    {
        up.reset(); down.reset();
        inHp.clear(); c1.clear(); c2.clear(); c3.clear();
        br1.clear(); br2.clear(); br3.clear();
        toneLo.clear(); toneHi.clear(); toneAir.clear();
        spHp.clear(); spLp.clear(); spBand.clear();
        scoop.clear(); scoopLo.clear(); sagLp.clear(); dc.clear();
        s3z = 0; preDc = 0;
        for (float& x : dry) x = 0;
        dr = 0;
    }
};

struct Engine
{
    void prepare(float sr)
    {
        sr_ = sr > 1000.0f ? sr : 48000.0f;
        reset();
    }
    void set(const Settings& s) { cur_ = s; }
    void reset()
    {
        L_.clear(); R_.clear();
        env_ = 0;
        smByp_ = -1;
        primed_ = false;
    }

    void process(const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        if (!inL || !outL || n <= 0) return;
        if (!inR) inR = inL;
        if (!outR) outR = outL;

        const float fs = sr_;
        const float fs2 = fs * 2.0f;
        const bool bent = cur_.bend;
        const float sag = bent ? cur_.bSag : 0.0f;
        const float bias = bent ? (cur_.bBias - 0.5f) * 0.16f : 0.0f;
        const float bright = 0.46f + (bent ? cur_.bBright * 0.7f : 0.0f);
        const float scoop = bent ? cur_.bScoop : 0.0f;
        const float gate = bent ? cur_.bGate : 0.0f;
        const float nfb = bent ? cur_.bNfb : 0.0f;
        const int voice = bent ? cur_.bVoice : 0;
        const float hard = voice == 1 ? 0.95f : (voice == 2 ? 0.02f : 0.22f);
        const float drive = clampf(cur_.drive, 0.0f, 1.0f);
        const float g1 = 2.4f + 2.2f * drive;
        const float g2 = 1.6f + 14.5f * drive * drive;
        const float g3 = 1.35f + 6.5f * drive;
        const float tone = clampf(cur_.tone, 0.0f, 1.0f);
        const float volG = std::pow(clampf(cur_.vol, 0.0f, 1.0f), 1.55f) * 1.18f;
        const float boostDb = std::pow(clampf(cur_.boost, 0.0f, 1.0f), 1.45f) * 16.0f;
        const float boostG = std::exp(boostDb * 0.11512925f);
        const float inG = std::pow(10.0f, clampf(cur_.inputDb, -24.0f, 12.0f) / 20.0f);
        const float tightHz = 32.0f + clampf(cur_.tight, 0.0f, 1.0f) * 300.0f;
        const int spk = cur_.speaker < 0 ? 0 : (cur_.speaker > 2 ? 2 : cur_.speaker);
        const float mix = clampf(cur_.mix, 0.0f, 1.0f);
        const bool rock = cur_.rockOn;
        const bool boostOn = cur_.boostOn;
        const float bypT = (rock || boostOn) ? 0.0f : 1.0f;
        if (smByp_ < 0.0f) smByp_ = bypT;
        const float xf = coef(0.006f, fs);
        const float eAtt = coef(0.004f, fs);
        const float eRel = coef(0.08f, fs);
        const float clipA = (0.55f + hard) * (1.0f + sag * 1.6f);
        const float clipB = (1.20f + hard * 1.3f) * (1.0f + sag * 1.6f);

        auto arm = [&](Chan& c) {
            c.inHp.set(tightHz, fs2);
            c.c1.set(78.0f, fs2); c.c2.set(90.0f, fs2); c.c3.set(70.0f, fs2);
            c.br1.set(1700.0f, fs2); c.br2.set(2100.0f, fs2); c.br3.set(2400.0f, fs2);
            c.toneLo.set(720.0f, fs);
            c.toneHi.set(2200.0f, fs);
            c.toneAir.set(8600.0f, fs);
            c.spHp.set(spk == 2 ? 75.0f : 88.0f, fs);
            c.spLp.set(spk == 2 ? 3900.0f : 5600.0f, fs);
            c.spBand.set(spk == 2 ? 1600.0f : 2500.0f, fs);
            // Scoop band: 300 Hz .. 1.8 kHz (difference of two one-pole low-passes), a real mid band.
            c.scoop.set(1800.0f, fs);
            c.scoopLo.set(300.0f, fs);
            c.sagLp.set(2400.0f - sag * 1400.0f, fs);
            c.dc.set(18.0f, fs);
        };
        arm(L_); arm(R_);

        auto stage = [&](Pole& brightP, float x, float g, float b) {
            const float y = (x + bright * brightP.hp(x)) * g + b;
            const float a = y >= 0.0f ? clipA : clipB;
            const float s = y / (1.0f + a * std::fabs(y));
            return clampf(s, -1.2f, 1.2f);
        };

        auto rockWet = [&](Chan& c, float x) {
            float y0, y1;
            c.up.push(x, y0, y1);
            auto chain = [&](float s) {
                s = c.inHp.hp(s);
                s = stage(c.br1, s, g1, 0.02f + bias);
                s = stage(c.br2, s, g2, -0.015f - bias * 0.5f);
                const float nIn = s - nfb * 0.5f * c.s3z;
                const float o = stage(c.br3, nIn, g3, 0.01f + bias * 0.25f);
                c.s3z = o;
                return o;
            };
            const float a = chain(y0);
            const float b = chain(y1);
            float y = c.down.push(a, b);

            const float dark = c.toneLo.lp(y);
            const float presence = y - c.toneHi.lp(y);
            const float mid = c.scoop.lp(y) - c.scoopLo.lp(y);
            y = dark * (1.0f - tone) + y * (0.40f + 0.75f * tone);
            y += tone * tone * 0.55f * presence;
            y -= scoop * 1.3f * mid;
            y = c.toneAir.lp(y);
            if (sag > 0.0f) y = y * (1.0f - sag) + c.sagLp.lp(y) * sag;
            y *= volG;

            if (spk == 1)
            {
                const float hp = c.spHp.hp(y);
                const float band = hp - c.spBand.lp(hp);
                y = c.spLp.lp(hp + 0.42f * band);
            }
            else if (spk == 2)
            {
                const float hp = c.spHp.hp(y);
                const float band = hp - c.spBand.lp(hp);
                y = c.spLp.lp(hp + 0.22f * band) * 1.05f;
            }
            c.preDc = y;
            return c.dc.hp(y);
        };

        auto pushDry = [&](Chan& c, float x) {
            c.dry[c.dr] = x;
            const float d = c.dry[(c.dr + 32 - kLatency) & 31];
            c.dr = (c.dr + 1) & 31;
            return d;
        };

        // Prime: the stages add fixed bias offsets, so silence has a steady DC at the output. Run a
        // short block of zeros through the chain once after reset and start the DC blocker already
        // settled on it, so silence in is silence out from sample 0 (no 100 ms load thump).
        if (!primed_)
        {
            primed_ = true;
            for (int i = 0; i < 512; ++i) { rockWet(L_, 0.0f); rockWet(R_, 0.0f); }
            L_.dc.z = L_.preDc; R_.dc.z = R_.preDc;
        }

        // The chain above always runs the clippers. Rock-off must be the clean input, and both-off
        // must be the raw input. Split it so the bypass path does not depend on filter state.
        for (int i = 0; i < n; ++i)
        {
            const float rawL = inL[i], rawR = inR[i];
            const float xL = rawL * inG, xR = rawR * inG;
            const float peak = 0.5f * (std::fabs(xL) + std::fabs(xR));
            env_ += (peak > env_ ? eAtt : eRel) * (peak - env_);
            float gGate = 1.0f;
            if (gate > 0.0f)
            {
                const float th = 0.008f + gate * 0.05f;
                const float open = clampf((env_ - th) / (th + 1.0e-4f), 0.0f, 1.0f);
                gGate = 1.0f - gate * (1.0f - open);
            }

            const float dL = pushDry(L_, xL);
            const float dR = pushDry(R_, xR);
            float yL = rock ? rockWet(L_, xL) * gGate : xL;
            float yR = rock ? rockWet(R_, xR) * gGate : xR;
            if (boostOn)
            {
                yL *= boostG; yR *= boostG;
                const float k = 0.08f * clampf(cur_.boost, 0.0f, 1.0f);
                yL = yL / (1.0f + k * std::fabs(yL));
                yR = yR / (1.0f + k * std::fabs(yR));
            }
            if (rock)
            {
                yL = dL * (1.0f - mix) + yL * mix;
                yR = dR * (1.0f - mix) + yR * mix;
            }
            else
            {
                yL = xL * (1.0f - mix) + yL * mix;
                yR = xR * (1.0f - mix) + yR * mix;
            }
            yL = clampf(softCeil(yL), -0.98f, 0.98f);
            yR = clampf(softCeil(yR), -0.98f, 0.98f);

            smByp_ += xf * (bypT - smByp_);
            const float b = smByp_;
            outL[i] = yL * (1.0f - b) + rawL * b;
            outR[i] = yR * (1.0f - b) + rawR * b;
        }
    }

    float sr_ = 48000.0f;

private:
    static float softCeil(float x)
    {
        const float a = std::fabs(x);
        if (a <= 0.82f) return x;
        const float s = 0.82f + 0.14f * (a - 0.82f) / (0.14f + (a - 0.82f));
        return std::copysign(s, x);
    }

    Settings cur_{};
    Chan L_, R_;
    float env_ = 0, smByp_ = -1;
    bool primed_ = false;
};

}  // namespace rkz
