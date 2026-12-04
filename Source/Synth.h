#pragma once
#include "Common.h"

// ---------------------------------------------------------------- parametre goruntusu
struct EnvP { float a = .01f, d = .3f, s = .5f, r = .3f, speed = 1.f, level = 0.f, pan = 0.f, cutoff = 0.f; };

struct SynthParams
{
    // filtre
    float cutoff = 8000.f, reso = 0.2f, fapmode = 0.f, keytrk = 0.3f, fvel = 0.2f, route = 1.f;
    int   ftype = 0;
    // amp
    float aA = .005f, aD = .3f, aS = .7f, aR = .25f, aapmode = 0.f, avel = .5f, pan = 0.f;
    // osc
    int   wave[3] = { 2, 2, 0 };
    float det[3]  = { 0, 0, 0 }, semi[3] = { 0, 0, 0 }, vco[3] = { .8f, .6f, 0.f };
    // zarflar
    EnvP  env[2];
    // glide / pitch
    bool  glideOn = false;
    float glideTime = 0.08f, glideSpeed = 12.f;
    float bendRange = 2.f, vibDepth = 0.f;
    int   voices = 12;
};

namespace mb
{
constexpr float kTwoPi = 6.28318530718f;

inline float polyBlep (float t, float dt)
{
    if (t < dt)         { t /= dt;               return t + t - t * t - 1.f; }
    if (t > 1.f - dt)   { t = (t - 1.f) / dt;    return t * t + t + t + 1.f; }
    return 0.f;
}

struct EnvC { float inc = .01f, dc = .001f, s = .5f, rc = .001f; };

inline EnvC makeEnv (float a, float d, float s, float r, float speed, float sr)
{
    speed = juce::jmax (0.05f, speed);
    EnvC c;
    c.inc = 1.f / (juce::jmax (a / speed, 0.0007f) * sr);
    c.dc  = 1.f - std::exp (-4.6f / (juce::jmax (d / speed, 0.002f) * sr));
    c.rc  = 1.f - std::exp (-4.6f / (juce::jmax (r / speed, 0.002f) * sr));
    c.s   = s;
    return c;
}

struct Env
{
    enum Stage { Idle, Atk, Dec, Sus, Rel };
    Stage st = Idle;
    float v = 0.f;

    void on()  { st = Atk; }
    void off() { if (st != Idle) st = Rel; }

    float tick (const EnvC& c)
    {
        switch (st)
        {
            case Atk: v += c.inc; if (v >= 1.f) { v = 1.f; st = Dec; } break;
            case Dec: v += (c.s - v) * c.dc; if (std::abs (v - c.s) < 1e-4f) { v = c.s; st = Sus; } break;
            case Sus: v = c.s; break;
            case Rel: v -= v * c.rc; if (v < 1e-4f) { v = 0.f; st = Idle; } break;
            default: break;
        }
        return v;
    }
};

// Zavalishin TPT durum degisken filtresi
struct SVF
{
    float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;

    void reset() { s1 = s2 = 0; }
    void set (float fc, float kk, float sr)
    {
        fc = juce::jlimit (20.f, sr * 0.45f, fc);
        const float g = std::tan (juce::MathConstants<float>::pi * fc / sr);
        k = kk;
        a1 = 1.f / (1.f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    inline void run (float v0, float& lp, float& bp, float& hp)
    {
        const float v3 = v0 - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.f * v1 - s1;
        s2 = 2.f * v2 - s2;
        bp = v1; lp = v2; hp = v0 - k * v1 - v2;
    }
};

// ---------------------------------------------------------------- ses
class Voice
{
public:
    bool active = false, gate = false, sustained = false;
    int note = 60;
    float vel = 1.f, cur = 60.f;
    unsigned age = 0;

    void start (int n, float v, float fromNote)
    {
        const bool was = active;
        active = true; gate = true; sustained = false;
        note = n; vel = v; cur = fromNote;
        if (! was)
        {
            for (auto& row : ph) for (auto& x : row) x = rand01();
            for (int i = 0; i < 3; ++i) bpA[i] = bpB[i] = 0.f;
            f1.reset(); f2.reset();
            ampEnv.v = 0.f;
        }
        ampEnv.on();
        env1.v = 0.f; env1.on();
        env2.v = 0.f; env2.on();
    }

    void release()
    {
        gate = false; sustained = false;
        ampEnv.off(); env1.off(); env2.off();
    }

    void render (float* L, float* R, int n, const SynthParams& p, float sr, float bend, float mod, float lfo)
    {
        const EnvC ac = makeEnv (p.aA, p.aD, p.aS, p.aR, 1.f, sr);
        const EnvC c1 = makeEnv (p.env[0].a, p.env[0].d, p.env[0].s, p.env[0].r, p.env[0].speed, sr);
        const EnvC c2 = makeEnv (p.env[1].a, p.env[1].d, p.env[1].s, p.env[1].r, p.env[1].speed, sr);

        const float gcoef = p.glideOn
            ? 1.f - std::exp (-4.6f / (juce::jmax (0.0005f, (p.glideTime / juce::jmax (0.1f, p.glideSpeed / 12.f))) * sr))
            : 1.f;
        const float vibCents = p.vibDepth * 100.f * (0.25f + 0.75f * mod);
        const float lfoInc = 5.5f / sr;
        const bool  shape = std::abs (p.aapmode) > 0.01f;
        const float curveExp = std::exp (-p.aapmode * 1.2f);
        const float velGain = (1.f - p.avel) + p.avel * vel;
        const float kcoef = 2.f - 1.95f * p.reso;

        float gl = 0.7f, gr = 0.7f, lvlMod = 1.f;

        for (int i = 0; i < n; ++i)
        {
            cur += ((float) note - cur) * gcoef;             // glide (kapaliysa gcoef = 1 -> aninda)
            lfo += lfoInc; if (lfo >= 1.f) lfo -= 1.f;

            const float ae = ampEnv.tick (ac);
            const float e1 = env1.tick (c1);
            const float e2 = env2.tick (c2);
            if (ampEnv.st == Env::Idle) { active = false; break; }

            if ((i & 15) == 0)
            {
                // filtre + pan kontrol hizinda guncellenir
                float oct = p.keytrk * ((float) note - 60.f) / 12.f
                          + p.fvel * (vel - 0.5f) * 4.f
                          + e1 * p.env[0].cutoff * 5.f + e2 * p.env[1].cutoff * 5.f
                          + p.fapmode * ae * 5.f;
                const float fc = p.cutoff * std::exp2 (oct);
                f1.set (fc, kcoef, sr);
                f2.set (fc, 1.3f, sr);

                const float pn = juce::jlimit (-1.f, 1.f, p.pan + e1 * p.env[0].pan + e2 * p.env[1].pan);
                const float a = (pn + 1.f) * juce::MathConstants<float>::pi * 0.25f;
                gl = std::cos (a); gr = std::sin (a);
                lvlMod = (1.f - p.env[0].level + p.env[0].level * e1) * (1.f - p.env[1].level + p.env[1].level * e2);
            }

            // pitch
            const float vib = std::sin (kTwoPi * lfo) * vibCents * 0.01f;
            const float basePitch = cur + bend + vib;

            float sum = 0.f;
            for (int k = 0; k < 3; ++k)
            {
                if (p.vco[k] < 0.001f) continue;
                const float semis = basePitch + p.semi[k] + p.det[k] * 0.01f;
                const float freq = 440.f * std::exp2 ((semis - 69.f) / 12.f);
                const float dt = juce::jlimit (0.00001f, 0.45f, freq / sr);
                sum += p.vco[k] * osc (k, p.wave[k], dt);
            }
            sum *= 0.5f;

            // filtre
            float l1, b1, h1, l2, b2, h2, fo;
            f1.run (sum, l1, b1, h1);
            switch (p.ftype)
            {
                case 0:  f2.run (l1, l2, b2, h2); fo = l2; break;
                case 1:  fo = l1; break;
                case 2:  f2.run (h1, l2, b2, h2); fo = h2; break;
                case 3:  fo = h1; break;
                case 4:  fo = b1 * kcoef; break;
                default: fo = l1 + h1; break;
            }
            fo = std::tanh (fo);
            const float o = p.route * fo + (1.f - p.route) * sum;

            const float env = shape ? std::pow (ae, curveExp) : ae;
            const float amp = env * velGain * lvlMod;
            L[i] += o * amp * gl;
            R[i] += o * amp * gr;
        }
    }

private:
    float ph[3][5] {};
    float bpA[3] {}, bpB[3] {};
    SVF f1, f2;
    Env ampEnv, env1, env2;
    unsigned rs = 12345u;

    float rand01() { rs = rs * 1664525u + 1013904223u; return (float) (rs >> 8) * (1.f / 16777216.f); }

    static inline void adv (float& p, float dt) { p += dt; if (p >= 1.f) p -= 1.f; }
    static inline float saw (float p, float dt) { return 2.f * p - 1.f - polyBlep (p, dt); }

    float osc (int k, int wave, float dt)
    {
        float* p = ph[k];
        float s = 0.f;
        switch (wave)
        {
            case 0: s = std::sin (kTwoPi * p[0]); adv (p[0], dt); break;
            case 1: s = 4.f * std::abs (p[0] - 0.5f) - 1.f; adv (p[0], dt); break;
            case 2: s = saw (p[0], dt); adv (p[0], dt); break;
            case 3:
            {
                const float q = p[0];
                s = (q < 0.5f ? 1.f : -1.f) + polyBlep (q, dt) - polyBlep (std::fmod (q + 0.5f, 1.f), dt);
                adv (p[0], dt); break;
            }
            case 4:
            {
                const float q = p[0], w = 0.25f;
                s = (q < w ? 1.f : -1.f) + polyBlep (q, dt) - polyBlep (std::fmod (q + 1.f - w, 1.f), dt);
                adv (p[0], dt); break;
            }
            case 5:   // bandpass saw
            {
                const float x = saw (p[0], dt);
                adv (p[0], dt);
                bpA[k] += juce::jmin (0.9f, kTwoPi * 7.f * dt)  * (x - bpA[k]);
                bpB[k] += juce::jmin (0.9f, kTwoPi * 1.2f * dt) * (x - bpB[k]);
                s = (bpA[k] - bpB[k]) * 2.2f; break;
            }
            case 6:   // super saw
            {
                static const float dtn[5] = { -0.0125f, -0.006f, 0.f, 0.0065f, 0.0135f };
                for (int j = 0; j < 5; ++j) { s += saw (p[j], dt * (1.f + dtn[j])); adv (p[j], dt * (1.f + dtn[j])); }
                s *= 0.38f; break;
            }
            default: s = rand01() * 2.f - 1.f; break;   // noise
        }
        return s;
    }
};

class Synth
{
public:
    static constexpr int kMaxVoices = 16;

    void prepare (double sampleRate) { sr = (float) sampleRate; allNotesOff(); }

    void noteOn (int note, float vel, const SynthParams& p)
    {
        const int lim = juce::jlimit (1, kMaxVoices, p.voices);
        Voice* v = nullptr;
        for (int i = 0; i < lim; ++i) if (! voices[i].active) { v = &voices[i]; break; }
        if (v == nullptr)
        {
            v = &voices[0];
            for (int i = 0; i < lim; ++i) if (voices[i].age < v->age) v = &voices[i];
        }
        const float from = (p.glideOn && lastNote >= 0) ? (float) lastNote : (float) note;
        v->start (note, vel, from);
        v->age = ++counter;
        lastNote = note;
    }

    void noteOff (int note)
    {
        for (auto& v : voices)
            if (v.active && v.gate && v.note == note)
            {
                if (sustainDown) v.sustained = true; else v.release();
            }
    }

    void setSustain (bool d)
    {
        sustainDown = d;
        if (! d) for (auto& v : voices) if (v.active && v.sustained) v.release();
    }

    void allNotesOff() { for (auto& v : voices) if (v.active) v.release(); }
    void setPitchWheel (float x) { pitchWheel = x; }
    void setModWheel (float x) { modWheel = x; }

    void render (float* L, float* R, int n, const SynthParams& p)
    {
        const float bend = pitchWheel * p.bendRange;
        for (auto& v : voices)
            if (v.active) v.render (L, R, n, p, sr, bend, modWheel, lfoPhase);
        lfoPhase += (5.5f / sr) * (float) n;
        lfoPhase -= std::floor (lfoPhase);
    }

private:
    Voice voices[kMaxVoices];
    float sr = 44100.f, pitchWheel = 0.f, modWheel = 0.f, lfoPhase = 0.f;
    unsigned counter = 0;
    int lastNote = -1;
    bool sustainDown = false;
};
} // namespace mb
