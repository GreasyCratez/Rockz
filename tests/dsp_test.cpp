// dsp_test.cpp - Rockz measurements. Exit 0 = all pass.
#include "rock_engine.h"
#include "rock_map.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace rk;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)
static float FS = 44100.0f;

static void defaults(float* v) { for (int i = 0; i < kNumParams; ++i) v[i] = kDef[i]; }
static rkz::Settings setOf(const ProgDef& pd)
{
    float v[kNumParams]; defaults(v);
    for (const KV& x : pd.kv) v[x.p] = x.v;
    return toSettings(v);
}
static rkz::Settings initS() { float v[kNumParams]; defaults(v); return toSettings(v); }

struct Out { std::vector<float> L, R; };
static Out run(rkz::Engine& e, const rkz::Settings& s, const std::vector<float>& in, int blk = 64)
{
    Out o; o.L.resize(in.size()); o.R.resize(in.size());
    e.set(s);
    for (size_t p = 0; p < in.size(); p += (size_t)blk)
    {
        const int n = (int)std::min((size_t)blk, in.size() - p);
        e.process(&in[p], &in[p], &o.L[p], &o.R[p], n);
    }
    return o;
}
static std::vector<float> sine(double f, double sec, float a)
{
    std::vector<float> v((size_t)(sec * FS));
    for (size_t i = 0; i < v.size(); ++i) v[i] = a * (float)std::sin(2.0 * 3.14159265358979 * f * (double)i / FS);
    return v;
}
static std::vector<float> pluck(double sec)
{
    std::vector<float> x((size_t)(sec * FS));
    const double notes[4] = { 110.0, 146.83, 164.81, 98.0 };
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double)i / FS; const int k = (int)(t / 0.5); const double tt = t - k * 0.5;
        const double ph = std::fmod(tt * notes[k % 4], 1.0);
        x[i] = (float)(0.4 * (2 * ph - 1) * std::exp(-tt / 0.11));
    }
    return x;
}
static double rms(const std::vector<float>& v, size_t a, size_t b)
{
    double s = 0; size_t n = 0;
    for (size_t i = a; i < b && i < v.size(); ++i, ++n) s += (double)v[i] * v[i];
    return std::sqrt(s / (double)std::max<size_t>(1, n));
}
static double db(double x) { return 20.0 * std::log10(x + 1e-20); }
static float peak(const Out& o)
{
    float p = 0;
    for (size_t i = 0; i < o.L.size(); ++i) p = std::max(p, std::max(std::fabs(o.L[i]), std::fabs(o.R[i])));
    return p;
}
static bool finite(const Out& o)
{
    for (size_t i = 0; i < o.L.size(); ++i) if (!std::isfinite(o.L[i]) || !std::isfinite(o.R[i])) return false;
    return true;
}
static int harmonics(const std::vector<float>& v, double f0)
{
    // a rough 2nd-harmonic ratio via Goertzel-ish correlation, returned in cB so the caller can print
    const size_t a = (size_t)(0.2 * FS);
    double s1 = 0, c1 = 0, s2 = 0, c2 = 0;
    for (size_t i = a; i < v.size(); ++i)
    {
        const double t = (double)i / FS;
        s1 += v[i] * std::sin(2 * 3.14159265358979 * f0 * t);
        c1 += v[i] * std::cos(2 * 3.14159265358979 * f0 * t);
        s2 += v[i] * std::sin(4 * 3.14159265358979 * f0 * t);
        c2 += v[i] * std::cos(4 * 3.14159265358979 * f0 * t);
    }
    const double a1 = std::sqrt(s1 * s1 + c1 * c1);
    const double a2 = std::sqrt(s2 * s2 + c2 * c2);
    return (int)std::lround(db(a2 / (a1 + 1e-20)));
}

int main()
{
    const auto pk = pluck(2.0);
    const size_t skip = (size_t)(0.3 * FS);
    const double inR = rms(pk, skip, pk.size());

    rkz::Engine e;
    e.prepare(FS);
    auto s = initS();
    e.set(s); e.reset();
    auto o = run(e, s, pk);
    std::printf("Init  %+.1f dB  peak %.3f  L-R %.4f\n", db(rms(o.L, skip, o.L.size()) / inR), peak(o),
                (float)(rms(o.L, skip, o.L.size()) - rms(o.R, skip, o.R.size())));
    CHECK(finite(o), "init not finite");
    CHECK(peak(o) < 0.98f, "init peak %.3f", peak(o));
    CHECK(std::fabs(rms(o.L, skip, o.L.size()) - rms(o.R, skip, o.R.size())) < 1.0e-4, "init not centred");
    CHECK(db(rms(o.L, skip, o.L.size()) / inR) > -2.5 && db(rms(o.L, skip, o.L.size()) / inR) < 2.5,
          "init level %+.1f", db(rms(o.L, skip, o.L.size()) / inR));

    // both switches off: exact bypass after the crossfade
    rkz::Settings off = s; off.rockOn = false; off.boostOn = false;
    e.prepare(FS); e.set(off); e.reset();
    auto by = run(e, off, pk);
    double bdiff = 0;
    for (size_t i = skip; i < pk.size(); ++i) bdiff = std::max(bdiff, (double)std::fabs(by.L[i] - pk[i]));
    CHECK(bdiff < 1.0e-6, "bypass not exact (%.3g)", bdiff);

    // boost alone is louder and cleaner than the rock channel
    rkz::Settings clean = s; clean.rockOn = false; clean.boostOn = true; clean.boost = 0.55f; clean.mix = 1;
    e.prepare(FS); e.set(clean); e.reset();
    auto cl = run(e, clean, sine(440, 0.4, 0.15f));
    rkz::Settings dirt = s; dirt.boostOn = false; dirt.drive = 0.85f; dirt.vol = 0.5f; dirt.speaker = 0; dirt.mix = 1;
    e.prepare(FS); e.set(dirt); e.reset();
    auto dr = run(e, dirt, sine(440, 0.4, 0.15f));
    const int hClean = harmonics(cl.L, 440);
    const int hDirt = harmonics(dr.L, 440);
    std::printf("harmonics clean %d dB  dirt %d dB\n", hClean, hDirt);
    CHECK(hDirt > hClean + 6, "drive did not add harmonics (%d vs %d)", hDirt, hClean);

    // bright tone has more top than dark tone
    rkz::Settings dark = dirt; dark.tone = 0.05f; dark.drive = 0.6f; dark.vol = 0.35f;
    rkz::Settings bright = dark; bright.tone = 0.95f;
    std::vector<float> grit((size_t)(0.35 * FS));
    for (size_t i = 0; i < grit.size(); ++i)
        grit[i] = 0.22f * (float)std::sin(2 * 3.14159265358979 * (180.0 + 900.0 * (double)i / grit.size()) * (double)i / FS);
    e.prepare(FS); e.set(dark); e.reset();
    auto dk = run(e, dark, grit);
    e.prepare(FS); e.set(bright); e.reset();
    auto br = run(e, bright, grit);
    auto hi = [](const std::vector<float>& v) {
        double acc = 0; float z = 0; const float a = 0.35f;
        for (size_t i = (size_t)(0.05 * FS); i < v.size(); ++i) { z += a * (v[i] - z); float d = v[i] - z; acc += (double)d * d; }
        return acc;
    };
    std::printf("tone HF dark %.3g bright %.3g\n", hi(dk.L), hi(br.L));
    CHECK(hi(br.L) > hi(dk.L) * 1.4, "bright tone was not brighter");

    // bend off, knobs at full, matches knobs at zero
    rkz::Settings stock = s;
    rkz::Settings knobs = s;
    knobs.bSag = knobs.bBias = knobs.bBright = knobs.bScoop = knobs.bGate = knobs.bNfb = 1;
    knobs.bVoice = 2; knobs.bend = false;
    e.prepare(FS); e.set(stock); e.reset();
    auto A = run(e, stock, pk);
    e.prepare(FS); e.set(knobs); e.reset();
    auto B = run(e, knobs, pk);
    int mismatch = 0;
    for (size_t i = 0; i < A.L.size(); ++i)
        if (A.L[i] != B.L[i] || A.R[i] != B.R[i]) ++mismatch;
    CHECK(mismatch == 0, "bend off not bit-identical (%d)", mismatch);

    for (const ProgDef& pd : programs())
    {
        e.prepare(FS);
        auto st = setOf(pd);
        e.set(st); e.reset();
        auto r = run(e, st, pk);
        const double rr = rms(r.L, skip, r.L.size());
        std::printf("  %-18s %+.1f dB  peak %.3f\n", pd.name, db(rr / inR), peak(r));
        CHECK(finite(r), "%s not finite", pd.name);
        CHECK(peak(r) < 0.98f, "%s peak %.3f", pd.name, peak(r));
        if (pd.name[0] != 0)
        {
            CHECK(db(rr / inR) > -5.0, "%s quiet %+.1f", pd.name, db(rr / inR));
            CHECK(db(rr / inR) < 4.0, "%s hot %+.1f", pd.name, db(rr / inR));
        }
    }

    std::vector<float> noise((size_t)(0.4 * FS));
    uint32_t rng = 3;
    for (float& x : noise) { rng = rng * 1664525u + 1013904223u; x = ((rng >> 8) * (1.0f / 16777216.0f) * 2.0f - 1.0f) * 0.5f; }
    rkz::Settings wild = s;
    wild.drive = 1; wild.tone = 1; wild.boost = 1; wild.vol = 1; wild.bend = true;
    wild.bSag = 1; wild.bBright = 1; wild.bScoop = 1; wild.bVoice = 1; wild.tight = 0.8f;
    e.prepare(FS); e.set(wild); e.reset();
    auto fz = run(e, wild, noise, 32);
    CHECK(finite(fz) && peak(fz) < 1.02f, "fuzz peak %.3f", peak(fz));

    auto t0 = std::chrono::steady_clock::now();
    e.prepare(48000); e.set(s); e.reset();
    std::vector<float> blk(128, 0.15f);
    for (int i = 0; i < 400; ++i) e.process(blk.data(), blk.data(), blk.data(), blk.data(), 128);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("CPU %.2f %% of one core at 48 kHz\n", 100.0 * ms / (400 * 128 / 48.0));

    if (fails) { std::printf("%d FAIL\n", fails); return 1; }
    std::printf("ALL PASS\n");
    return 0;
}
