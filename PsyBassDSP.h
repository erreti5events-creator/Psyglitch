#pragma once
// PsyBass v0.2 - motore (header-only, senza JUCE)
// Mono, oversampling 2x: corda fisica stile VB-1 + 2 oscillatori in somma + sub + ladder 24 dB.
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <atomic>
#include <vector>

namespace pb
{
constexpr float kPi = 3.14159265358979f, kTwoPi = 6.28318530717959f;
inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float fastTanh (float x) { x = clampf (x, -3.0f, 3.0f); const float x2 = x * x; return x * (27.0f + x2) / (27.0f + 9.0f * x2); }
inline float mtof (float n) { return 440.0f * std::exp2 ((n - 69.0f) * (1.0f / 12.0f)); }

struct Rng
{
    uint32_t s = 0x2545F491u;
    float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 8388608.0f) - 1.0f; }
};

inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt;             return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

enum Wave { wSine = 0, wTri, wSaw, wSquare, wPulse };

struct Osc
{
    float ph = 0, triState = 0;
    void reset() { ph = 0; triState = 0; }
    float next (int wave, float dt)
    {
        dt = std::min (dt, 0.45f);
        float v;
        switch (wave)
        {
            case wSine: v = std::sin (kTwoPi * ph); break;
            case wTri:  v = 1.0f - 4.0f * std::fabs (ph - 0.5f); break;
            case wSaw:  v = 2.0f * ph - 1.0f - polyBlep (ph, dt); break;
            default:
            {
                const float pw = wave == wSquare ? 0.5f : 0.22f;
                v = ph < pw ? 1.0f : -1.0f;
                v += polyBlep (ph, dt);
                float t2 = ph - pw; if (t2 < 0) t2 += 1.0f;
                v -= polyBlep (t2, dt);
                v -= 2.0f * pw - 1.0f;
            }
        }
        ph += dt;
        if (ph >= 1.0f) ph -= 1.0f;
        return v;
    }
};

// ADSR con tempi "veri": attacco lineare in ms, decay/release arrivano a -40 dB nel tempo impostato
struct Env
{
    enum { Idle, Att, Dec, Sus, Rel } st = Idle;
    float v = 0, sr = 96000, aInc = 1, dC = 0, rC = 0, sus = 0;
    void set (float aMs, float dMs, float s, float rMs)
    {
        aInc = aMs < 0.05f ? 1.0f : 1.0f / (aMs * 0.001f * sr);
        dC = std::exp (std::log (0.01f) / std::max (1.0f, dMs * 0.001f * sr));
        rC = std::exp (std::log (0.01f) / std::max (1.0f, rMs * 0.001f * sr));
        sus = s;
    }
    void on() { st = Att; }
    void off() { if (st != Idle) st = Rel; }
    bool idle() const { return st == Idle; }
    float next()
    {
        switch (st)
        {
            case Att: v += aInc; if (v >= 1.0f) { v = 1.0f; st = Dec; } break;
            case Dec: v = sus + (v - sus) * dC; if (std::fabs (v - sus) < 1e-4f) { v = sus; st = Sus; } break;
            case Sus: v = sus; break;
            case Rel: v *= rC; if (v < 1e-4f) { v = 0; st = Idle; } break;
            default: break;
        }
        return v;
    }
};

struct Ladder
{
    float s[4] {};
    void reset() { s[0] = s[1] = s[2] = s[3] = 0; }
    float process (float x, float g, float k)
    {
        const float G = g / (1.0f + g), G2 = G * G, G3 = G2 * G, G4 = G3 * G;
        const float S = (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]) / (1.0f + g);
        const float y4 = (G4 * x + S) / (1.0f + k * G4);
        float u = fastTanh (x * (1.0f + 0.6f * k) - k * y4);
        for (int i = 0; i < 4; ++i) { const float v = (u - s[i]) * G; const float y = v + s[i]; s[i] = y + v; u = y; }
        return u;
    }
};

// corda Karplus-Strong in stile VB-1
struct String
{
    static constexpr int kSize = 65536, kMask = kSize - 1;
    std::vector<float> buf, tmp;
    int w = 0; float lp = 0;
    String() { buf.assign (kSize, 0.0f); tmp.assign (kSize, 0.0f); }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); lp = 0; }
    float read (float d) const
    {
        const float pos = (float) w - d + (float) kSize;
        const int i = (int) pos; const float f = pos - (float) i;
        const float xm1 = buf[(size_t) ((i - 1) & kMask)], x0 = buf[(size_t) (i & kMask)], x1 = buf[(size_t) ((i + 1) & kMask)], x2 = buf[(size_t) ((i + 2) & kMask)];
        const float c = (x1 - xm1) * 0.5f, v = x0 - x1, wv = c + v, a = wv + v + (x2 - x0) * 0.5f, b = wv + a;
        return (((a * f) - b) * f + c) * f + x0;
    }
    void pluck (float period, float pickFrac, float bright, Rng& rng)
    {
        const int N = std::clamp ((int) std::lround (period), 8, kSize / 2 - 8);
        const float apex = std::max (1.0f, pickFrac * (float) N), rest = std::max (1.0f, (float) N - apex);
        for (int i = 0; i < N; ++i)
            tmp[(size_t) i] = ((float) i < apex ? (float) i / apex : ((float) N - (float) i) / rest) + bright * 0.08f * rng.bi();
        const float harm = 1.0f + bright * bright * 70.0f;
        const float alpha = 1.0f - std::exp (-kTwoPi * harm / (float) N);
        for (int pass = 0; pass < 2; ++pass)
        {
            float y = tmp[(size_t) (N - 1)];
            for (int i = 0; i < 2 * N; ++i) { const int k = i % N; y += alpha * (tmp[(size_t) k] - y); if (i >= N) tmp[(size_t) k] = y; }
        }
        float mean = 0; for (int i = 0; i < N; ++i) mean += tmp[(size_t) i];
        mean /= (float) N;
        float peak = 1e-6f; for (int i = 0; i < N; ++i) { tmp[(size_t) i] -= mean; peak = std::max (peak, std::fabs (tmp[(size_t) i])); }
        const float g = 0.9f / peak;
        for (int i = 0; i < 2 * N; ++i) buf[(size_t) ((w - 2 * N + i + kSize) & kMask)] = tmp[(size_t) (i % N)] * g;
        lp = 0;
    }
    float process (float delay, float loopGain, float damp, float pickupDelay)
    {
        delay = clampf (delay, 3.0f, (float) kSize * 0.4f);
        const float y = read (delay);
        lp = y + damp * (lp - y);
        buf[(size_t) w] = lp * loopGain;
        const float tap = read (delay + pickupDelay);
        w = (w + 1) & kMask;
        return y - tap;
    }
};

struct Params
{
    float volumeDb = -6, glideMs = 0; bool legato = false; float velSens = 0.2f, drive = 0.15f;
    float vbLevel = 0.8f; int vbOct = 0; float vbWave = 0.5f, vbPick = 0.25f, vbPickup = 0.3f, vbDamper = 0.5f;
    int o1Wave = wSaw, o1Oct = 0, o1Semi = 0; float o1Fine = 0, o1Level = 0;
    int o2Wave = wSquare, o2Oct = 0, o2Semi = 0; float o2Fine = 0, o2Level = 0;
    int subWave = 0, subOct = 1; float subLevel = 0.35f; bool subThru = false;
    float cutoff = 1800, reso = 0.15f, fEnv = 0.3f, fKey = 0.5f, fDrive = 0.1f;
    float fA = 0.5f, fD = 120, fS = 0, fR = 40;
    float aA = 0.3f, aD = 300, aS = 0.8f, aR = 25;
    float pitchAmt = 0, pitchTime = 12, click = 0;
};

static const int kSubOctaves[4] = { 1, 0, -1, -2 }; // scelte "+1", "0", "-1", "-2"

//==============================================================================
class Engine
{
public:
    std::atomic<float> displayFreq { 0.0f };

    void prepare (double baseRate)
    {
        sr = (float) baseRate * 2.0f; // oversampling 2x
        aEnv.sr = fEnv.sr = sr;
        aEnv = Env {}; aEnv.sr = sr; fEnv = Env {}; fEnv.sr = sr;
        strA.clear(); strB.clear(); gA = gB = 0; activeA = true;
        lad.reset(); o1.reset(); o2.reset(); sub.reset();
        heldN = 0; hasPlayed = false;
        dcX = dcY = 0; clickEnv = 0; clickHp = 0;
        designDecimator();
        std::fill (std::begin (hist), std::end (hist), 0.0f); hpos = 0;
        smoothC = std::exp (-1.0f / (0.005f * sr));
        first = true;
    }

    void setParams (const Params& np)
    {
        p = np;
        aEnv.set (p.aA, p.aD, p.aS, p.aR);
        fEnv.set (p.fA, p.fD, p.fS, p.fR);
        glideC = p.glideMs > 0.5f ? std::exp (-1.0f / (p.glideMs / 3.0f * 0.001f * sr)) : 0.0f;
        pitchC = std::exp (std::log (0.01f) / std::max (1.0f, p.pitchTime * 0.001f * sr));
        volT = std::pow (10.0f, p.volumeDb * 0.05f);
        cutT = std::log2 (clampf (p.cutoff, 20.0f, 20000.0f));
        if (first) { volS = volT; cutS = cutT; first = false; }
    }

    void setBend (float st) { bend = st; }

    void noteOn (int note, float vel)
    {
        const bool was = heldN > 0;
        removeHeld (note);
        if (heldN < 16) held[heldN++] = note;
        target = (float) note;
        const bool glide = p.glideMs > 0.5f && (p.legato ? was : hasPlayed);
        if (! glide) cur = target;
        hasPlayed = true;
        if (! (was && p.legato)) trigger (vel);
    }
    void noteOff (int note)
    {
        removeHeld (note);
        if (heldN == 0) { aEnv.off(); fEnv.off(); return; }
        const float nt = (float) held[heldN - 1];
        if (nt != target) { target = nt; if (p.glideMs <= 0.5f) cur = target; if (! p.legato) trigger (velocity); }
    }
    void allOff() { heldN = 0; aEnv.off(); fEnv.off(); }

    // genera n campioni a frequenza base (2n interni + decimazione)
    void render (float* out, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float a = renderOne();
            const float b = renderOne();
            out[i] = decimate (a, b);
        }
        displayFreq.store (aEnv.idle() ? 0.0f : mtof (cur + bend));
    }

private:
    void removeHeld (int note) { int j = 0; for (int i = 0; i < heldN; ++i) if (held[i] != note) held[j++] = held[i]; heldN = j; }

    void trigger (float vel)
    {
        velocity = vel;
        aEnv.on(); fEnv.on();
        pitchEnv = 1.0f;
        clickEnv = 1.0f;
        o1.reset(); o2.reset(); sub.reset(); // fase sempre uguale: attacco identico a ogni nota
        // corda: nuova plettrata sulla corda libera, la vecchia sfuma (niente clic)
        String& s = activeA ? strB : strA;
        activeA = ! activeA;
        const float f = mtof (cur + bend + (float) p.vbOct * 12.0f + p.pitchAmt);
        s.pluck (sr / f, 0.02f + 0.48f * p.vbPick, p.vbWave, rng);
        (activeA ? gA : gB) = 1.0f;
    }

    float stringSample (float period)
    {
        const float d = p.vbDamper;
        const float damp = 0.05f + 0.6f * d;
        const float t60 = 5.0f * std::pow (0.012f, d);
        const float loopGain = std::pow (10.0f, -3.0f * period / (t60 * sr));
        const float delay = period - damp / (1.0f - damp);
        const float pf = 0.03f + 0.47f * p.vbPickup;
        const float makeup = 1.0f / std::max (0.3f, 2.0f * std::sin (kPi * pf));
        const float fade = 1.0f / (0.004f * sr);
        float out = 0;
        if (gA > 0) { out += strA.process (delay, loopGain, damp, pf * delay) * gA; if (! activeA) gA = std::max (0.0f, gA - fade); }
        if (gB > 0) { out += strB.process (delay, loopGain, damp, pf * delay) * gB; if (activeA) gB = std::max (0.0f, gB - fade); }
        return out * makeup;
    }

    float renderOne()
    {
        cur = target + (cur - target) * glideC;
        volS = volT + (volS - volT) * smoothC;
        cutS = cutT + (cutS - cutT) * smoothC;
        const float pe = pitchEnv; pitchEnv *= pitchC;
        const float ae = aEnv.next(), fe = fEnv.next();
        if (aEnv.idle()) { dcX = dcY = 0; return 0.0f; }

        const float note = cur + bend;
        const float pitch = note + p.pitchAmt * pe;
        float x = 0;
        if (p.vbLevel > 1e-4f) x += stringSample (sr / mtof (pitch + (float) p.vbOct * 12.0f)) * p.vbLevel;
        else stringSample (sr / mtof (pitch)); // tiene viva la corda
        if (p.o1Level > 1e-4f) x += o1.next (p.o1Wave, mtof (pitch + (float) (p.o1Oct * 12 + p.o1Semi) + p.o1Fine * 0.01f) / sr) * p.o1Level;
        if (p.o2Level > 1e-4f) x += o2.next (p.o2Wave, mtof (pitch + (float) (p.o2Oct * 12 + p.o2Semi) + p.o2Fine * 0.01f) / sr) * p.o2Level;
        x *= 0.7f;

        float subS = 0;
        if (p.subLevel > 1e-4f)
        {
            static const int subMap[3] = { wSine, wTri, wSquare };
            subS = sub.next (subMap[std::clamp (p.subWave, 0, 2)], mtof (pitch + 12.0f * (float) kSubOctaves[std::clamp (p.subOct, 0, 3)]) / sr) * p.subLevel * 0.8f;
        }
        if (p.subThru) x += subS;

        // click d'attacco (rumore filtrato passa-alto, ~3 ms)
        if (p.click > 0.001f && clickEnv > 1e-4f)
        {
            const float nz = rng.bi();
            const float hp = nz - clickHp; clickHp = nz; // derivata: rumore piu' brillante
            x += hp * clickEnv * p.click * 0.45f;
            clickEnv *= std::exp (-1.0f / (0.0025f * sr));
        }

        // filtro ladder 24 dB, tarato sul registro del basso
        const float oct = cutS + p.fEnv * 6.0f * fe + p.fKey * (note - 33.0f) / 12.0f;
        const float fc = clampf (std::exp2 (oct), 20.0f, std::min (16000.0f, 0.45f * sr));
        const float g = std::tan (kPi * fc / sr);
        const float dr = 1.0f + p.fDrive * 4.0f;
        float y = lad.process (x * dr, g, p.reso * 4.0f) / std::sqrt (dr);

        if (p.drive > 0.001f) { const float gg = 1.0f + p.drive * 5.0f; y = fastTanh (y * gg) / fastTanh (gg); }
        if (! p.subThru) y += subS;

        const float amp = ae * (1.0f - p.velSens * (1.0f - velocity)) * volS;
        y *= amp;
        const float d = y - dcX + 0.99967f * dcY; dcX = y; dcY = d;
        return clampf (d, -2.0f, 2.0f);
    }

    // FIR passa-basso (finestra Blackman-Harris) per tornare alla frequenza base
    void designDecimator()
    {
        const double fc = 0.235; // rispetto alla frequenza interna
        const int M = kTaps - 1;
        double sum = 0;
        for (int i = 0; i < kTaps; ++i)
        {
            const double n = i - M / 2.0;
            const double sinc = n == 0 ? 2.0 * fc : std::sin (2.0 * M_PI * fc * n) / (M_PI * n);
            const double w = 0.35875 - 0.48829 * std::cos (2 * M_PI * i / M) + 0.14128 * std::cos (4 * M_PI * i / M) - 0.01168 * std::cos (6 * M_PI * i / M);
            coef[i] = (float) (sinc * w);
            sum += coef[i];
        }
        for (auto& c : coef) c = (float) (c / sum);
    }
    float decimate (float a, float b)
    {
        hist[hpos] = a; hist[hpos + kTaps] = a; hpos = (hpos + 1) % kTaps;
        hist[hpos] = b; hist[hpos + kTaps] = b; hpos = (hpos + 1) % kTaps;
        float acc = 0;
        const float* h = hist + hpos;
        for (int i = 0; i < kTaps; ++i) acc += coef[i] * h[i];
        return acc;
    }

    static constexpr int kTaps = 63;
    float coef[kTaps] {};
    float hist[kTaps * 2] {};
    int hpos = 0;

    Params p;
    float sr = 96000;
    Env aEnv, fEnv;
    Osc o1, o2, sub;
    Ladder lad;
    String strA, strB;
    float gA = 0, gB = 0; bool activeA = true;
    Rng rng;
    int held[16] {}, heldN = 0; bool hasPlayed = false, first = true;
    float target = 33, cur = 33, bend = 0, velocity = 1;
    float glideC = 0, pitchEnv = 0, pitchC = 0, clickEnv = 0, clickHp = 0;
    float volT = 0.5f, volS = 0.5f, cutT = 11, cutS = 11, smoothC = 0.99f;
    float dcX = 0, dcY = 0;
};
} // namespace pb
