#pragma once
// PsyGlitch - motore DSP (header-only, nessuna dipendenza da JUCE)
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <atomic>

namespace pg
{
constexpr int kNumFx = 12;
enum Fx { fxRetrig = 0, fxShuffle, fxStretch, fxReverse, fxTape, fxGater, fxLooper, fxFilter, fxFreqShift, fxComb, fxPitch, fxEcho };
static const char* const kFxNames[kNumFx] =
    { "Retrigger", "Shuffler", "Stretcher", "Reverser", "Tape Stop", "Gater",
      "Looper", "Filter", "Freq Shift", "Comb Reso", "Pitch Grain", "Echo" };

constexpr int kMaxSteps = 32;
constexpr int kNumPatterns = 4;
constexpr int kBarBins = 1024;

// tabelle delle divisioni (durata in quarti)
static const char* const kStepDivNames[] = { "1/8", "1/16", "1/32" };
static const double      kStepDivBeats[] = { 0.5, 0.25, 0.125 };
static const char* const kRtDivNames[]   = { "1/16", "1/32", "1/64", "1/128", "1/24", "1/48", "1/96" };
static const double      kRtDivBeats[]   = { 0.25, 0.125, 0.0625, 0.03125, 1.0 / 6.0, 1.0 / 12.0, 1.0 / 24.0 };
static const char* const kShDivNames[]   = { "1/8", "1/16", "1/32", "1/64" };
static const double      kShDivBeats[]   = { 0.5, 0.25, 0.125, 0.0625 };
static const char* const kGtDivNames[]   = { "1/16", "1/32", "1/64", "1/24", "1/48" };
static const double      kGtDivBeats[]   = { 0.25, 0.125, 0.0625, 1.0 / 6.0, 1.0 / 12.0 };
static const char* const kLpLenNames[]   = { "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };
static const double      kLpLenBeats[]   = { 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 };
static const char* const kEcDivNames[]   = { "1/4", "1/8", "1/8D", "1/16", "1/8T", "1/16T" };
static const double      kEcDivBeats[]   = { 1.0, 0.5, 0.75, 0.25, 1.0 / 3.0, 1.0 / 6.0 };

constexpr float kPi = 3.14159265358979f;

inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
};

inline uint32_t hash32 (uint32_t a, uint32_t b)
{
    uint32_t h = a ^ (b * 0x9E3779B1u);
    h ^= h >> 15; h *= 0x2c1b3c6du;
    h ^= h >> 12; h *= 0x297a2d39u;
    h ^= h >> 15;
    return h;
}

struct Params
{
    float mix = 1, outDb = 0; bool limiter = true;
    int stepDiv = 1, patLen = 16, pattern = 0; float chance = 1; bool tie = true; int liveFx = 0; float xfadeMs = 4;
    int rtDiv = 1; float rtPitch = 0, rtDecay = 0;
    int shDiv = 2; float shRange = 1, shRev = 0.3f;
    float stAmt = 2; int stMode = 0;
    float rvSpeed = 1;
    float tpTime = 0.6f, tpCurve = 1.5f; int tpMode = 0;
    int gtDiv = 1; float gtWidth = 0.5f, gtSmooth = 0.3f;
    int lpLen = 2;
    int flType = 0; float flFrom = 8000, flTo = 300, flReso = 0.4f;
    float fsFrom = 150, fsTo = 150, fsMix = 1;
    float cbFreq = 220, cbFb = 0.85f, cbDamp = 0.3f, cbMix = 0.7f;
    float psFrom = 0, psTo = 12, psMix = 1;
    int ecDiv = 1; float ecFb = 0.5f, ecTone = 0.5f, ecMix = 0.6f;
};

//==============================================================================
struct SVF
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    float process (float x, float g, float k, int type)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        if (type == 0) return v2;
        if (type == 1) return x - k * v1 - v2;
        return v1 * k;
    }
};

// trasformata di Hilbert IIR (coefficienti di Olli Niemitalo) per il frequency shifter
struct Hilbert
{
    struct AP
    {
        float a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        float p (float x) { const float y = a2 * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
    };
    AP a[4], b[4];
    float bDelay = 0;
    Hilbert()
    {
        const float ca[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
        const float cb[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
        for (int i = 0; i < 4; ++i) { a[i].a2 = ca[i] * ca[i]; b[i].a2 = cb[i] * cb[i]; }
    }
    void process (float x, float& re, float& im)
    {
        float ya = x, yb = x;
        for (auto& f : a) ya = f.p (ya);
        for (auto& f : b) yb = f.p (yb);
        re = ya;
        im = bDelay;
        bDelay = yb;
    }
};

// limiter trasparente con lookahead (uscita pulita, niente clipping)
struct Limiter
{
    std::vector<float> dl[2];
    int la = 64, w = 0;
    float gain = 1, atkC = 0, relC = 0;
    void prepare (double sr)
    {
        la = std::max (8, (int) std::ceil (0.0015 * sr));
        for (auto& d : dl) d.assign ((size_t) la, 0.0f);
        w = 0; gain = 1;
        atkC = std::exp (-1.0f / (0.2f * (float) la));
        relC = std::exp (-1.0f / (0.08f * (float) sr));
    }
    void process (float& l, float& r, bool on, float ceiling)
    {
        const float outL = dl[0][(size_t) w], outR = dl[1][(size_t) w];
        dl[0][(size_t) w] = l; dl[1][(size_t) w] = r;
        w = (w + 1) % la;
        if (on)
        {
            float peak = 0.0f;
            for (int i = 0; i < la; ++i)
                peak = std::max (peak, std::max (std::fabs (dl[0][(size_t) i]), std::fabs (dl[1][(size_t) i])));
            const float target = peak > ceiling ? ceiling / peak : 1.0f;
            gain = target < gain ? target + (gain - target) * atkC : target + (gain - target) * relC;
            l = clampf (outL * gain, -ceiling, ceiling);
            r = clampf (outR * gain, -ceiling, ceiling);
        }
        else
        {
            gain = 1.0f;
            l = outL; r = outR;
        }
    }
};

struct Segment
{
    int fx = -1;        // effetto in uscita (-1 = dry)
    int intended = -1;  // effetto previsto dal pattern (per il tie)
    int64_t s0 = 0;     // campione assoluto di inizio
    double L = 1;       // durata in campioni
    uint32_t seed = 1;
};

//==============================================================================
class Engine
{
public:
    std::atomic<int> pattern[kNumPatterns][kMaxSteps];

    // dati per la grafica (letti dalla GUI)
    static constexpr int kScopeSize = 1 << 17;
    std::vector<float> scope;
    std::atomic<int> scopeWrite { 0 }, lastBeatPos { 0 }, prevBeatPos { 0 };
    float barMinIn[kBarBins] {}, barMaxIn[kBarBins] {}, barMinOut[kBarBins] {}, barMaxOut[kBarBins] {};
    std::atomic<double> vizPpq { 0.0 };
    std::atomic<int> vizStep { 0 }, vizFx { -1 };

    Engine()
    {
        for (auto& p : pattern) for (auto& s : p) s.store (-1);
        scope.assign ((size_t) kScopeSize, 0.0f);
    }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        int need = 1;
        while (need < (int) (sr * 16.0)) need <<= 1;
        hist[0].assign ((size_t) need, 0.0f);
        hist[1].assign ((size_t) need, 0.0f);
        mask = need - 1;
        histSize = need;

        int cneed = 1;
        while (cneed < (int) (sr / 20.0) + 8) cneed <<= 1;
        comb[0].assign ((size_t) cneed, 0.0f); comb[1].assign ((size_t) cneed, 0.0f);
        cmask = cneed - 1;
        echo[0].assign ((size_t) (sr * 3.0) + 8, 0.0f); echo[1].assign ((size_t) (sr * 3.0) + 8, 0.0f);
        ew = 0; cw = 0;

        limiter.prepare (sr);
        now = 0; ppq = 0; curStepIdx = INT64_MIN; curBeat = INT64_MIN; lastBin = -1;
        cur = prev = Segment {};
        fadePos = fadeLen = 1;
        svf[0].reset(); svf[1].reset();
        fsPhase = 0; pitchPhase = 0; combLp[0] = combLp[1] = 0; ecLp[0] = ecLp[1] = 0;
        mixS = 1; gainS = 1; smoothC = std::exp (-1.0f / (0.01f * (float) sr));
    }

    int latency() const { return limiter.la; }

    void process (float* L, float* R, int n, const Params& prm, double bpm, double hostPpq, bool playing)
    {
        p = prm;
        bpm = std::clamp (bpm, 30.0, 400.0);
        beatS = 60.0 / bpm * sr;
        if (playing) ppq = hostPpq;
        const double stepBeats = kStepDivBeats[std::clamp (p.stepDiv, 0, 2)];
        const double stepS = stepBeats * beatS;
        fadeLen = std::max (1, (int) (p.xfadeMs * 0.001 * sr));
        const float mixT  = p.mix;
        const float gainT = std::pow (10.0f, p.outDb * 0.05f);
        const float ceiling = 0.966f; // -0.3 dBFS

        int sw = scopeWrite.load (std::memory_order_relaxed);

        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            hist[0][(size_t) (now & mask)] = inL;
            hist[1][(size_t) (now & mask)] = inR;

            const int64_t stepIdx = (int64_t) std::floor (ppq / stepBeats + 1.0e-9);
            if (stepIdx != curStepIdx) onStep (stepIdx, stepS);

            const float a = fadePos < fadeLen ? (float) fadePos / (float) fadeLen : 1.0f;
            if (fadePos < fadeLen) ++fadePos;

            processShared (inL, inR);

            float wl, wr;
            evalSeg (cur, inL, inR, wl, wr);
            if (a < 1.0f)
            {
                float pl, pr;
                evalSeg (prev, inL, inR, pl, pr);
                wl = pl + (wl - pl) * a;
                wr = pr + (wr - pr) * a;
            }

            // echo: mandata solo durante gli step Echo, la coda continua
            const float send = (cur.fx == fxEcho ? a : 0.0f) + (prev.fx == fxEcho ? 1.0f - a : 0.0f);
            float el, er;
            processEcho (inL * send, inR * send, el, er);
            wl += el * p.ecMix;
            wr += er * p.ecMix;

            mixS  = mixT  + (mixS - mixT) * smoothC;
            gainS = gainT + (gainS - gainT) * smoothC;
            float ol = (inL + (wl - inL) * mixS) * gainS;
            float orr = (inR + (wr - inR) * mixS) * gainS;
            if (! std::isfinite (ol)) ol = 0.0f;
            if (! std::isfinite (orr)) orr = 0.0f;
            limiter.process (ol, orr, p.limiter, ceiling);
            L[i] = ol; R[i] = orr;

            // --- grafica
            const float mono = 0.5f * (ol + orr);
            scope[(size_t) sw] = mono;
            sw = (sw + 1) & (kScopeSize - 1);
            const int64_t beat = (int64_t) std::floor (ppq);
            if (beat != curBeat)
            {
                curBeat = beat;
                prevBeatPos.store (lastBeatPos.load());
                lastBeatPos.store (sw);
            }
            double barPos = std::fmod (ppq, 4.0);
            if (barPos < 0) barPos += 4.0;
            const int bin = std::clamp ((int) (barPos / 4.0 * kBarBins), 0, kBarBins - 1);
            const float inMono = 0.5f * (inL + inR);
            if (bin != lastBin)
            {
                lastBin = bin;
                barMinIn[bin] = barMaxIn[bin] = inMono;
                barMinOut[bin] = barMaxOut[bin] = mono;
            }
            else
            {
                barMinIn[bin] = std::min (barMinIn[bin], inMono); barMaxIn[bin] = std::max (barMaxIn[bin], inMono);
                barMinOut[bin] = std::min (barMinOut[bin], mono); barMaxOut[bin] = std::max (barMaxOut[bin], mono);
            }

            ++now;
            ppq += 1.0 / beatS;
        }
        scopeWrite.store (sw, std::memory_order_release);
        vizPpq.store (ppq);
        vizFx.store (cur.fx);
    }

private:
    // ---------------------------------------------------------------- sequencer
    void onStep (int64_t stepIdx, double stepS)
    {
        curStepIdx = stepIdx;
        const int patLen = std::clamp (p.patLen, 1, kMaxSteps);
        const int pat = std::clamp (p.pattern, 0, kNumPatterns - 1);
        const int sIn = (int) (((stepIdx % patLen) + patLen) % patLen);
        vizStep.store (sIn);

        int fx, runLen = 1;
        if (p.liveFx > 0)
        {
            fx = std::min (p.liveFx - 1, kNumFx - 1);
            runLen = 16;
        }
        else
        {
            fx = pattern[pat][sIn].load();
            if (fx >= 0)
                for (int k = 1; k < patLen; ++k)
                {
                    if (pattern[pat][(sIn + k) % patLen].load() == fx) ++runLen;
                    else break;
                }
        }

        if (p.tie && fx >= 0 && fx == cur.intended)
            return; // continua lo stesso blocco (legato)

        prev = cur;
        fadePos = 0;
        cur.intended = fx;
        cur.fx = (fx >= 0 && (p.liveFx > 0 || rng.uni() < p.chance)) ? fx : -1;
        cur.s0 = now;
        cur.L = std::max (1.0, runLen * stepS);
        cur.seed = rng.next();
    }

    // ---------------------------------------------------------------- lettura storico
    void readHist (double pos, float& l, float& r) const
    {
        if (pos > (double) now) pos = (double) now;
        if (pos < (double) (now - histSize + 4)) { l = r = 0.0f; return; }
        const double fl = std::floor (pos);
        const int64_t ip = (int64_t) fl;
        const float f = (float) (pos - fl);
        auto at = [this] (int c, int64_t k) { return hist[c][(size_t) (k & mask)]; };
        if (f == 0.0f) { l = at (0, ip); r = at (1, ip); return; }
        if (ip + 2 > now)
        {
            l = at (0, ip) + (at (0, std::min (ip + 1, now)) - at (0, ip)) * f;
            r = at (1, ip) + (at (1, std::min (ip + 1, now)) - at (1, ip)) * f;
            return;
        }
        for (int c = 0; c < 2; ++c)
        {
            const float xm1 = at (c, ip - 1), x0 = at (c, ip), x1 = at (c, ip + 1), x2 = at (c, ip + 2);
            const float cc = (x1 - xm1) * 0.5f, v = x0 - x1, wv = cc + v;
            const float aa = wv + v + (x2 - x0) * 0.5f, bb = wv + aa;
            const float y = (((aa * f) - bb) * f + cc) * f + x0;
            (c == 0 ? l : r) = y;
        }
    }

    float edge (double u, double len) const
    {
        const double fadeN = std::min (0.0015 * sr, len * 0.25);
        if (fadeN < 1.0) return 1.0f;
        return (float) std::min (1.0, std::min (u / fadeN, (len - u) / fadeN));
    }

    const Segment* segFor (int fx) const
    {
        if (cur.fx == fx) return &cur;
        if (fadePos < fadeLen && prev.fx == fx) return &prev;
        return nullptr;
    }
    float progress (const Segment& s) const { return clampf ((float) ((double) (now - s.s0) / s.L), 0.0f, 1.0f); }

    // ---------------------------------------------------------------- effetti "live" condivisi
    void processShared (float inL, float inR)
    {
        // Filter (sweep da From a To nel blocco)
        {
            float cut = p.flFrom;
            if (auto* s = segFor (fxFilter))
                cut = p.flFrom * std::pow (p.flTo / p.flFrom, progress (*s));
            cut = clampf (cut, 20.0f, 0.45f * (float) sr);
            const float g = std::tan (kPi * cut / (float) sr);
            const float k = 2.0f - 1.85f * p.flReso;
            filtL = svf[0].process (inL, g, k, p.flType);
            filtR = svf[1].process (inR, g, k, p.flType);
        }
        // Frequency shifter
        {
            float hz = p.fsFrom;
            if (auto* s = segFor (fxFreqShift)) hz = p.fsFrom + (p.fsTo - p.fsFrom) * progress (*s);
            fsPhase += hz / (float) sr;
            fsPhase -= std::floor (fsPhase);
            const float c = std::cos (2.0f * kPi * fsPhase), sn = std::sin (2.0f * kPi * fsPhase);
            float re, im;
            hil[0].process (inL, re, im); const float sl = re * c + im * sn;
            hil[1].process (inR, re, im); const float sr2 = re * c + im * sn;
            fsL = inL + (sl - inL) * p.fsMix;
            fsR = inR + (sr2 - inR) * p.fsMix;
        }
        // Comb resonator (metallico, pulito)
        {
            const float d = clampf ((float) sr / p.cbFreq, 2.0f, (float) (cmask - 2));
            const float damp = 0.05f + 0.85f * p.cbDamp;
            for (int c = 0; c < 2; ++c)
            {
                const float pos = (float) cw - d + (float) (cmask + 1);
                const int ip = (int) pos; const float f = pos - (float) ip;
                const float y = comb[c][(size_t) (ip & cmask)] * (1.0f - f) + comb[c][(size_t) ((ip + 1) & cmask)] * f;
                combLp[c] = y + damp * (combLp[c] - y);
                const float in = c == 0 ? inL : inR;
                float wv = in + p.cbFb * combLp[c];
                wv = wv / (1.0f + 0.1f * std::fabs (wv)); // protezione morbida, inudibile a livelli normali
                comb[c][(size_t) cw] = wv;
                const float wet = y * (1.0f - p.cbFb * 0.85f) * 1.5f;
                (c == 0 ? combOutL : combOutR) = in + (wet - in) * p.cbMix;
            }
            cw = (cw + 1) & cmask;
        }
        // Pitch shift granulare dallo storico
        {
            float semis = 0.0f;
            if (auto* s = segFor (fxPitch)) semis = p.psFrom + (p.psTo - p.psFrom) * progress (*s);
            const float ratio = std::exp2 (semis / 12.0f);
            const float G = (float) (0.05 * sr);
            pitchPhase += (1.0f - ratio) / G;
            pitchPhase -= std::floor (pitchPhase);
            float sl = 0, srr = 0;
            for (int k = 0; k < 2; ++k)
            {
                float ph = pitchPhase + 0.5f * (float) k;
                ph -= std::floor (ph);
                const float w = std::sin (kPi * ph);
                float l, r;
                readHist ((double) now - (double) (ph * G) - 2.0, l, r);
                sl += l * w * w; srr += r * w * w;
            }
            pitL = inL + (sl - inL) * p.psMix;
            pitR = inR + (srr - inR) * p.psMix;
        }
    }

    void processEcho (float inL, float inR, float& oL, float& oR)
    {
        const int size = (int) echo[0].size();
        const float d = clampf ((float) (kEcDivBeats[std::clamp (p.ecDiv, 0, 5)] * beatS), 16.0f, (float) (size - 4));
        const float pos = (float) ew - d + (float) size;
        int ip = (int) pos; const float f = pos - (float) ip;
        ip %= size;
        const int ip1 = (ip + 1) % size;
        const float dl = echo[0][(size_t) ip] * (1.0f - f) + echo[0][(size_t) ip1] * f;
        const float dr = echo[1][(size_t) ip] * (1.0f - f) + echo[1][(size_t) ip1] * f;
        const float tone = 0.1f + 0.85f * (1.0f - p.ecTone);
        ecLp[0] = dl + tone * (ecLp[0] - dl);
        ecLp[1] = dr + tone * (ecLp[1] - dr);
        // ping-pong: ingresso a sinistra, rimbalzo L <-> R
        echo[0][(size_t) ew] = 0.5f * (inL + inR) + p.ecFb * ecLp[1];
        echo[1][(size_t) ew] = p.ecFb * ecLp[0];
        ew = (ew + 1) % size;
        oL = dl; oR = dr;
    }

    // ---------------------------------------------------------------- effetti a buffer
    void evalSeg (const Segment& s, float inL, float inR, float& oL, float& oR) const
    {
        if (s.fx < 0) { oL = inL; oR = inR; return; }
        const double t = (double) (now - s.s0);
        const double prog = std::min (1.0, t / s.L);

        switch (s.fx)
        {
            case fxRetrig:
            {
                const double sl = std::max (16.0, kRtDivBeats[std::clamp (p.rtDiv, 0, 6)] * beatS);
                const double k = std::floor (t / sl);
                const double u = t - k * sl;
                double off = u;
                if (k > 0.0)
                {
                    const double r = std::exp2 (p.rtPitch * prog / 12.0);
                    off = std::fmod (u * r, sl);
                }
                readHist ((double) s.s0 + off, oL, oR);
                const float g = (float) (1.0 - p.rtDecay * prog) * edge (u, sl);
                oL *= g; oR *= g;
                return;
            }
            case fxShuffle:
            {
                const double sl = std::max (16.0, kShDivBeats[std::clamp (p.shDiv, 0, 3)] * beatS);
                const double j = std::floor (t / sl);
                const double u = t - j * sl;
                const int maxBack = std::max (1, (int) (p.shRange * beatS / sl));
                const uint32_t h = hash32 (s.seed, (uint32_t) j);
                const int back = 1 + (int) (h % (uint32_t) maxBack);
                const bool rev = (float) ((h >> 8) & 0xffff) / 65535.0f < p.shRev;
                const double src = (double) s.s0 + (j - back) * sl;
                readHist (rev ? src + sl - 1.0 - u : src + u, oL, oR);
                const float g = edge (u, sl);
                oL *= g; oR *= g;
                return;
            }
            case fxStretch:
            {
                const double st = std::max (1.0, (double) p.stAmt);
                if (p.stMode == 0)
                {
                    readHist ((double) s.s0 + t / st, oL, oR); // tape: rallenta e scende di pitch
                }
                else
                {
                    // grain: allunga mantenendo il pitch (texture aliena)
                    const double G = 0.04 * sr;
                    oL = oR = 0.0f;
                    for (int k = 0; k < 2; ++k)
                    {
                        const double tt = t + k * G * 0.5;
                        const double u = std::fmod (tt, G);
                        const double gStart = tt - u;
                        const double anchor = (double) s.s0 - G + gStart / st;
                        const float w = std::sin (kPi * (float) (u / G));
                        float l, r;
                        readHist (anchor + u, l, r);
                        oL += l * w * w; oR += r * w * w;
                    }
                }
                return;
            }
            case fxReverse:
            {
                readHist ((double) s.s0 - 1.0 - t * std::max (0.25, (double) p.rvSpeed), oL, oR);
                return;
            }
            case fxTape:
            {
                const double T = std::max (64.0, p.tpTime * s.L);
                const double c = p.tpCurve;
                double off; float g = 1.0f;
                if (p.tpMode == 0)
                {
                    if (t < T) off = T / (c + 1.0) * (1.0 - std::pow (1.0 - t / T, c + 1.0));
                    else { off = T / (c + 1.0); g = 0.0f; }
                    const double tail = 0.05 * T;
                    if (t > T - tail && t < T) g = (float) ((T - t) / tail);
                }
                else
                {
                    off = t < T ? T / (c + 1.0) * std::pow (t / T, c + 1.0) : T / (c + 1.0) + (t - T);
                }
                readHist ((double) s.s0 + off, oL, oR);
                oL *= g; oR *= g;
                return;
            }
            case fxGater:
            {
                const double gs = std::max (32.0, kGtDivBeats[std::clamp (p.gtDiv, 0, 4)] * beatS);
                const double ph = std::fmod (t / gs, 1.0);
                const double w = p.gtWidth;
                const double e = std::max (0.0006 * sr / gs, p.gtSmooth * 0.5 * std::min (w, 1.0 - w));
                double g;
                if (ph < w) g = std::min (1.0, std::min (ph / e, (w - ph) / e));
                else g = 0.0;
                oL = inL * (float) g; oR = inR * (float) g;
                return;
            }
            case fxLooper:
            {
                const double len = std::min (kLpLenBeats[std::clamp (p.lpLen, 0, 5)] * beatS, (double) histSize / 3.0);
                const double X = std::min (len * 0.25, 0.005 * sr);
                const double u = std::fmod (t, len);
                const double base = (double) s.s0 - len + u;
                readHist (base, oL, oR);
                if (u > len - X)
                {
                    const float a = (float) ((u - (len - X)) / X);
                    float l2, r2;
                    readHist (base - len, l2, r2);
                    oL += (l2 - oL) * a; oR += (r2 - oR) * a;
                }
                return;
            }
            case fxFilter:    oL = filtL;    oR = filtR;    return;
            case fxFreqShift: oL = fsL;      oR = fsR;      return;
            case fxComb:      oL = combOutL; oR = combOutR; return;
            case fxPitch:     oL = pitL;     oR = pitR;     return;
            case fxEcho:
            default:          oL = inL;      oR = inR;      return;
        }
    }

    Params p;
    double sr = 48000.0, beatS = 24000.0, ppq = 0.0;
    std::vector<float> hist[2];
    int64_t mask = 0, histSize = 0, now = 0;
    int64_t curStepIdx = INT64_MIN, curBeat = INT64_MIN;
    int lastBin = -1;
    Segment cur, prev;
    int fadePos = 1, fadeLen = 1;
    Rng rng;

    SVF svf[2];
    Hilbert hil[2];
    std::vector<float> comb[2], echo[2];
    int cmask = 0, cw = 0, ew = 0;
    float combLp[2] {}, ecLp[2] {};
    float fsPhase = 0, pitchPhase = 0;
    float filtL = 0, filtR = 0, fsL = 0, fsR = 0, combOutL = 0, combOutR = 0, pitL = 0, pitR = 0;
    float mixS = 1, gainS = 1, smoothC = 0.99f;
    Limiter limiter;
};
} // namespace pg
