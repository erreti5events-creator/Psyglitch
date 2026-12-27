#pragma once
// PsyGlitch v0.2 - motore DSP (header-only, nessuna dipendenza da JUCE)
// Ogni effetto ha la sua lane; gli effetti attivi nello stesso step lavorano in serie,
// nell'ordine delle lane (dall'alto in basso).
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <atomic>

namespace pg
{
constexpr int kNumFx = 14;
enum Fx { fxRetrig = 0, fxShuffle, fxStretch, fxReverse, fxTape, fxLooper,
          fxGater, fxFilter, fxPitch, fxFreqShift, fxComb, fxPhaser, fxFlanger, fxEcho };
static const char* const kFxNames[kNumFx] =
    { "Retrigger", "Shuffler", "Stretcher", "Reverser", "Tape Stop", "Looper",
      "Gater", "Filter", "Pitch Grain", "Freq Shift", "Comb Reso", "Phaser", "Flanger", "Echo" };
inline bool needsHistory (int fx)
{
    return fx == fxRetrig || fx == fxShuffle || fx == fxStretch || fx == fxReverse
        || fx == fxTape || fx == fxLooper || fx == fxPitch;
}

constexpr int kMaxSteps = 32;
constexpr int kNumPatterns = 4;
constexpr int kBarBins = 1024;

static const char* const kStepDivNames[] = { "1/8", "1/16", "1/32" };
static const double      kStepDivBeats[] = { 0.5, 0.25, 0.125 };
static const char* const kGtDivNames[]   = { "1/16", "1/32", "1/64", "1/24", "1/48" };
static const double      kGtDivBeats[]   = { 0.25, 0.125, 0.0625, 1.0 / 6.0, 1.0 / 12.0 };
static const char* const kLpLenNames[]   = { "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };
static const double      kLpLenBeats[]   = { 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 };
static const char* const kEcDivNames[]   = { "1/4", "1/8", "1/8D", "1/16", "1/8T", "1/16T" };
static const double      kEcDivBeats[]   = { 1.0, 0.5, 0.75, 0.25, 1.0 / 3.0, 1.0 / 6.0 };
// LFO di phaser/flanger: "Block" = un ciclo per blocco del sequencer
constexpr int kNumModRates = 11;
static const char* const kModRateNames[] = { "Block", "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" };
static const double      kModRateBeats[] = { 0.0, 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 };
static const int         kPhStages[]     = { 6, 14, 28, 42 };
static const float       kBassHz[]       = { 0.0f, 90.0f, 180.0f, 360.0f };

constexpr float kPi = 3.14159265358979f;
inline float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
};

// quantizzazione della durata (in quarti) come in Glitch 2: Free, Even, Triplet, Dotted
inline double quantizeBeats (double beats, int mode)
{
    if (mode <= 0) return beats;
    const double mul = mode == 2 ? 2.0 / 3.0 : (mode == 3 ? 1.5 : 1.0);
    const double e = std::round (std::log2 (beats / mul));
    return std::exp2 (e) * mul;
}

// filtro + mixer comuni (Retrigger, Shuffler, Stretcher)
struct ModMix { int fType = 0; float fFreq = 2000, fQ = 0.7f, mix = 1, pan = 0, vol = 1; };

struct Params
{
    float mix = 1, outDb = 0; bool limiter = true;
    int stepDiv = 1, patLen = 16, pattern = 0; float chance = 1; bool tie = true; int liveFx = 0; float xfadeMs = 4;
    // Retrigger
    int rtMode = 1; float rtInit = 0.125f, rtFinal = 0.125f, rtTrans = 1, rtDecay = 0, rtPitch = 0; ModMix rtM;
    // Shuffler
    int shMode = 1; float shMin = 0.125f, shMax = 0.5f, shRange = 2, shShuffle = 0.7f, shRepeat = 0.25f, shRev = 0.25f; ModMix shM;
    // Stretcher
    int stMode = 0; float stSpeed = 0.5f, stGrain = 60, stJitter = 0.2f, stSmooth = 0.6f, stGmDepth = 0, stGmAtk = 5, stGmRel = 150; ModMix stM;
    float rvSpeed = 1;
    float tpTime = 0.6f, tpCurve = 1.5f; int tpMode = 0;
    int lpLen = 2;
    int gtDiv = 1; float gtWidth = 0.5f, gtSmooth = 0.3f;
    int flType = 0; float flFrom = 8000, flTo = 300, flReso = 0.4f;
    float psFrom = 0, psTo = 12, psMix = 1;
    float fsFrom = 150, fsTo = -400, fsMix = 1;
    float cbFreq = 220, cbFb = 0.85f, cbDamp = 0.3f, cbMix = 0.7f;
    int ecDiv = 1; float ecFb = 0.5f, ecTone = 0.5f, ecMix = 0.6f;
    // Phaser (stile Uhbik-P)
    int phStages = 1; float phSpectrum = 800, phDepth = 0.6f, phFb = 0.3f, phMix = 0.5f; int phBass = 1;
    int phRate = 5, phWave = 0; float phPhase = 0, phOffset = 0.25f;
    // Flanger (stile Uhbik-F)
    float fgDepth = 4, fgDelay = 0.5f, fgMix = 1, fgAutomix = 0, fgFb = 0.5f, fgDrive = 0; int fgBass = 1;
    int fgRate = 0, fgWave = 1; float fgPhase = 0, fgOffset = 0.25f;
};

//==============================================================================
struct SVF
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    // type: 0 LP, 1 HP, 2 BP, 3 BS(notch)
    float process (float x, float g, float k, int type)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        switch (type)
        {
            case 0:  return v2;
            case 1:  return x - k * v1 - v2;
            case 2:  return v1 * k;
            default: return x - k * v1;
        }
    }
};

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
        re = ya; im = bDelay; bDelay = yb;
    }
};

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
        if (! on) { gain = 1.0f; l = outL; r = outR; return; }
        float peak = 0.0f;
        for (int i = 0; i < la; ++i)
            peak = std::max (peak, std::max (std::fabs (dl[0][(size_t) i]), std::fabs (dl[1][(size_t) i])));
        const float target = peak > ceiling ? ceiling / peak : 1.0f;
        gain = target < gain ? target + (gain - target) * atkC : target + (gain - target) * relC;
        l = clampf (outL * gain, -ceiling, ceiling);
        r = clampf (outR * gain, -ceiling, ceiling);
    }
};

// storico audio dell'ingresso di una lane
struct History
{
    std::vector<float> b[2];
    int64_t mask = 0, size = 0;
    void prepare (double sr)
    {
        int64_t need = 1;
        while (need < (int64_t) (sr * 8.0)) need <<= 1;
        b[0].assign ((size_t) need, 0.0f); b[1].assign ((size_t) need, 0.0f);
        mask = need - 1; size = need;
    }
    void write (int64_t now, float l, float r) { b[0][(size_t) (now & mask)] = l; b[1][(size_t) (now & mask)] = r; }
    void read (double pos, int64_t now, float& l, float& r) const
    {
        if (pos > (double) now) pos = (double) now;
        if (pos < (double) (now - size + 4)) { l = r = 0.0f; return; }
        const double fl = std::floor (pos);
        const int64_t ip = (int64_t) fl;
        const float f = (float) (pos - fl);
        auto at = [this] (int c, int64_t k) { return b[c][(size_t) (k & mask)]; };
        if (f == 0.0f) { l = at (0, ip); r = at (1, ip); return; }
        if (ip + 2 > now)
        {
            const int64_t i1 = std::min (ip + 1, now);
            l = at (0, ip) + (at (0, i1) - at (0, ip)) * f;
            r = at (1, ip) + (at (1, i1) - at (1, ip)) * f;
            return;
        }
        for (int c = 0; c < 2; ++c)
        {
            const float xm1 = at (c, ip - 1), x0 = at (c, ip), x1 = at (c, ip + 1), x2 = at (c, ip + 2);
            const float cc = (x1 - xm1) * 0.5f, v = x0 - x1, wv = cc + v;
            const float aa = wv + v + (x2 - x0) * 0.5f, bb = wv + aa;
            (c == 0 ? l : r) = (((aa * f) - bb) * f + cc) * f + x0;
        }
    }
};

struct Slice { double start = 0, len = 1, src = 0; bool shuf = false, rev = false; };

struct Segment
{
    bool on = false, intended = false;
    int64_t s0 = 0;
    double L = 1;
    double startPpq = 0, lenB = 1; // posizione del blocco nella timeline (in quarti)
    uint32_t seed = 1;
    // retrigger
    double rtStart = 0, rtLen = 0; int rtK = 0;
    // shuffler
    Slice sc, sn; bool shInit = false, scPrevShuf = false, haveLast = false; double lastSrc = 0;
    // stretcher
    double gAnchor[2] {}, gStart[2] {}, gNext = 0, gFade = 64, gOffset = 0; int gAct = 0; bool gInit = false;
};

struct Lane
{
    Segment cur, prev;
    int fadePos = 1;
    History h;
    SVF modF[2];
    // cache della ricerca nella timeline
    double cacheLo = 1, cacheHi = 0; int cacheId = -1;
    int curId = -1; double curStart = 0;
};

//============================================================================== timeline
// Blocchi in posizione assoluta di progetto (quarti). Lunghezza infinita: conta solo dove sono.
constexpr int kMaxBlocks = 512, kMaxAuto = 32, kMaxPts = 256;
struct Block { double start = 0, len = 0; };
struct APt { double beat = 0; float v = 0; };
struct AutoLane { int lane = 0, param = 0, n = 0; APt pts[kMaxPts]; };
struct Arrangement
{
    int version = 0;
    int nBlocks[kNumFx] {};
    Block blocks[kNumFx][kMaxBlocks];
    int nAuto = 0;
    AutoLane autos[kMaxAuto];
};
// valore di un'automazione in una posizione (lineare tra i punti, costante fuori)
inline float evalAuto (const AutoLane& a, double beat)
{
    if (a.n <= 0) return 0.0f;
    if (beat <= a.pts[0].beat) return a.pts[0].v;
    if (beat >= a.pts[a.n - 1].beat) return a.pts[a.n - 1].v;
    int lo = 0, hi = a.n - 1;
    while (hi - lo > 1) { const int m = (lo + hi) / 2; if (a.pts[m].beat <= beat) lo = m; else hi = m; }
    const double span = a.pts[hi].beat - a.pts[lo].beat;
    const float t = span > 1e-9 ? (float) ((beat - a.pts[lo].beat) / span) : 1.0f;
    return a.pts[lo].v + (a.pts[hi].v - a.pts[lo].v) * t;
}

//==============================================================================
class Engine
{
public:
    // grafica
    static constexpr int kScopeSize = 1 << 17;
    std::vector<float> scope;
    std::atomic<int> scopeWrite { 0 }, lastBeatPos { 0 }, prevBeatPos { 0 };
    float barMinIn[kBarBins] {}, barMaxIn[kBarBins] {}, barMinOut[kBarBins] {}, barMaxOut[kBarBins] {};
    std::atomic<double> vizPpq { 0.0 };
    std::atomic<int> vizStep { 0 };
    std::atomic<uint32_t> vizActive { 0 };

    Engine()
    {
        scope.assign ((size_t) kScopeSize, 0.0f);
    }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (int i = 0; i < kNumFx; ++i)
        {
            auto& ln = lanes[i];
            if (needsHistory (i)) ln.h.prepare (sr);
            ln.cur = ln.prev = Segment {}; ln.fadePos = 1; ln.modF[0].reset(); ln.modF[1].reset();
        }
        int fneed = 1;
        while (fneed < (int) (sr * 0.045) + 8) fneed <<= 1;
        for (auto& f : flBuf) f.assign ((size_t) fneed, 0.0f);
        fmask = fneed - 1; fw = 0;
        for (int c = 0; c < 2; ++c)
        {
            std::fill (std::begin (phZ[c]), std::end (phZ[c]), 0.0f);
            phLast[c] = fgLast[c] = fgDcX[c] = fgDcY[c] = 0.0f;
            phSplit[c].reset(); fgSplit[c].reset();
        }
        maxAge = (int64_t) (0.35 * (double) lanes[fxRetrig].h.size);
        int cneed = 1;
        while (cneed < (int) (sr / 20.0) + 8) cneed <<= 1;
        comb[0].assign ((size_t) cneed, 0.0f); comb[1].assign ((size_t) cneed, 0.0f);
        cmask = cneed - 1;
        echo[0].assign ((size_t) (sr * 3.0) + 8, 0.0f); echo[1].assign ((size_t) (sr * 3.0) + 8, 0.0f);
        ew = 0; cw = 0;
        limiter.prepare (sr);
        now = 0; ppq = 0; curStepIdx = INT64_MIN; curBeat = INT64_MIN; lastBin = -1; arrVersion = -1;
        for (auto& ln : lanes) { ln.cacheLo = 1; ln.cacheHi = 0; ln.curId = -1; ln.curStart = 0; }
        fadeLen = 1;
        svf[0].reset(); svf[1].reset();
        fsPhase = 0; pitchPhase = 0; combLp[0] = combLp[1] = 0; ecLp[0] = ecLp[1] = 0; env = 0;
        mixS = 1; gainS = 1; smoothC = std::exp (-1.0f / (0.01f * (float) sr));
    }

    int latency() const { return limiter.la; }

    void process (float* L, float* R, int n, const Params& prm, double bpmIn, double hostPpq, bool playing, const Arrangement* arr)
    {
        p = prm;
        const double bpm = std::clamp (bpmIn, 30.0, 400.0);
        beatS = 60.0 / bpm * sr;
        if (playing) ppq = hostPpq;
        fadeLen = std::max (1, (int) (p.xfadeMs * 0.001 * sr));
        const float gainT = std::pow (10.0f, p.outDb * 0.05f);
        const float ceiling = 0.966f;
        envAtk = std::exp (-1.0f / std::max (1.0f, p.stGmAtk * 0.001f * (float) sr));
        envRel = std::exp (-1.0f / std::max (1.0f, p.stGmRel * 0.001f * (float) sr));

        int sw = scopeWrite.load (std::memory_order_relaxed);
        uint32_t active = 0;

        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            updateLanes (arr, playing);

            float l = inL, r = inR;
            active = 0;
            for (int lane = 0; lane < kNumFx; ++lane)
            {
                processLane (lane, l, r);
                if (lanes[lane].cur.on) active |= (1u << lane);
            }

            mixS  = p.mix + (mixS - p.mix) * smoothC;
            gainS = gainT + (gainS - gainT) * smoothC;
            float ol = (inL + (l - inL) * mixS) * gainS;
            float orr = (inR + (r - inR) * mixS) * gainS;
            if (! std::isfinite (ol)) ol = 0.0f;
            if (! std::isfinite (orr)) orr = 0.0f;
            limiter.process (ol, orr, p.limiter, ceiling);
            L[i] = ol; R[i] = orr;

            // grafica
            const float mono = 0.5f * (ol + orr);
            scope[(size_t) sw] = mono;
            sw = (sw + 1) & (kScopeSize - 1);
            const int64_t beat = (int64_t) std::floor (ppq);
            if (beat != curBeat) { curBeat = beat; prevBeatPos.store (lastBeatPos.load()); lastBeatPos.store (sw); }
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
        vizActive.store (active);
    }

private:
    // ---------------------------------------------------------------- timeline
    void lookup (const Arrangement& a, int lane, Lane& ln) const
    {
        const int n = std::clamp (a.nBlocks[lane], 0, kMaxBlocks);
        const Block* bl = a.blocks[lane];
        int lo = 0, hi = n; // primo blocco con start > ppq
        while (lo < hi) { const int m = (lo + hi) / 2; if (bl[m].start <= ppq) lo = m + 1; else hi = m; }
        const int idx = lo - 1;
        if (idx >= 0 && ppq < bl[idx].start + bl[idx].len)
        {
            ln.cacheId = idx; ln.cacheLo = bl[idx].start; ln.cacheHi = bl[idx].start + bl[idx].len;
        }
        else
        {
            ln.cacheId = -1;
            ln.cacheLo = idx >= 0 ? bl[idx].start + bl[idx].len : -1.0e18;
            ln.cacheHi = idx + 1 < n ? bl[idx + 1].start : 1.0e18;
        }
    }

    void beginSeg (Lane& ln, bool want, double bs, double bl, bool forceNow)
    {
        ln.prev = ln.cur;
        ln.fadePos = 0;
        ln.cur = Segment {};
        ln.cur.intended = want;
        ln.cur.on = want;
        ln.cur.startPpq = bs;
        ln.cur.lenB = std::max (1.0e-3, bl);
        ln.cur.L = std::max (1.0, bl * beatS);
        // se entri dall'inizio del blocco resta allineato; se salti a meta' blocco parte da qui
        const double off = ppq - bs;
        ln.cur.s0 = (! forceNow && want && off >= 0.0 && off < 0.04) ? now - (int64_t) (off * beatS) : now;
        ln.cur.seed = rng.next();
    }

    void updateLanes (const Arrangement* a, bool playing)
    {
        if (a != nullptr && a->version != arrVersion)
        {
            arrVersion = a->version;
            for (auto& ln : lanes) { ln.cacheLo = 1; ln.cacheHi = 0; }
        }
        const int live = p.liveFx > 0 ? std::min (p.liveFx - 1, kNumFx - 1) : -1;
        for (int lane = 0; lane < kNumFx; ++lane)
        {
            auto& ln = lanes[lane];
            int id = -1; double bs = 0, bl = 0;
            if (playing && a != nullptr)
            {
                if (! (ppq >= ln.cacheLo && ppq < ln.cacheHi)) lookup (*a, lane, ln);
                id = ln.cacheId;
                if (id >= 0) { bs = a->blocks[lane][id].start; bl = a->blocks[lane][id].len; }
            }
            if (lane == live && id < 0) { id = -2; bs = std::floor (ppq / 4.0) * 4.0; bl = 4.0; } // Live FX: blocchi di 1 battuta
            const bool want = id != -1;
            if (want == ln.cur.intended && (! want || (id == ln.curId && bs == ln.curStart)))
            {
                // blocchi molto lunghi: riparte prima che l'audio esca dalla memoria
                if (want && (now - ln.cur.s0) > maxAge) beginSeg (ln, true, bs, bl, true);
                continue;
            }
            ln.curId = id; ln.curStart = bs;
            beginSeg (ln, want, bs, bl, false);
        }
    }

    float progress (const Segment& s) const { return clampf ((float) ((ppq - s.startPpq) / s.lenB), 0.0f, 1.0f); }

    const Segment* activeSeg (const Lane& ln) const
    {
        if (ln.cur.on) return &ln.cur;
        if (ln.fadePos < fadeLen && ln.prev.on) return &ln.prev;
        return nullptr;
    }

    float edge (double u, double len) const
    {
        const double fadeN = std::min (0.0015 * sr, len * 0.25);
        if (fadeN < 1.0) return 1.0f;
        return (float) std::min (1.0, std::min (u / fadeN, (len - u) / fadeN));
    }

    // ---------------------------------------------------------------- una lane della catena
    void processLane (int lane, float& l, float& r)
    {
        auto& ln = lanes[lane];
        const float dl = l, dr = r;
        if (needsHistory (lane)) ln.h.write (now, dl, dr);

        const float a = ln.fadePos < fadeLen ? (float) ln.fadePos / (float) fadeLen : 1.0f;
        if (ln.fadePos < fadeLen) ++ln.fadePos;
        const bool fading = a < 1.0f;

        // effetti "live" sempre in funzione per avere lo stato pronto
        float liveL = dl, liveR = dr;
        processLive (lane, ln, dl, dr, liveL, liveR);

        if (! ln.cur.on && ! (fading && ln.prev.on))
        {
            if (lane == fxEcho) { float el, er; processEcho (0.0f, 0.0f, el, er); l = dl + el * p.ecMix; r = dr + er * p.ecMix; }
            return;
        }

        float wl = 0, wr = 0, w = 0;
        if (ln.cur.on)            { float cl, cr; evalSeg (lane, ln.cur, ln, dl, dr, liveL, liveR, cl, cr); wl += cl * a; wr += cr * a; w += a; }
        if (fading && ln.prev.on) { float pl, pr; evalSeg (lane, ln.prev, ln, dl, dr, liveL, liveR, pl, pr); wl += pl * (1 - a); wr += pr * (1 - a); w += 1 - a; }
        const float wn = w > 1.0e-6f ? 1.0f / w : 0.0f;
        float xl = wl * wn, xr = wr * wn;

        // filtro + mixer di modulo (stile Glitch 2)
        if (lane == fxRetrig || lane == fxShuffle || lane == fxStretch)
        {
            const ModMix& m = lane == fxRetrig ? p.rtM : (lane == fxShuffle ? p.shM : p.stM);
            if (m.fType > 0)
            {
                const float g = std::tan (kPi * clampf (m.fFreq, 20.0f, 0.45f * (float) sr) / (float) sr);
                const float k = 1.0f / std::max (0.3f, m.fQ);
                xl = ln.modF[0].process (xl, g, k, m.fType - 1);
                xr = ln.modF[1].process (xr, g, k, m.fType - 1);
            }
            const float pl = std::sqrt (clampf (1.0f - m.pan, 0.0f, 1.0f)), pr = std::sqrt (clampf (1.0f + m.pan, 0.0f, 1.0f));
            xl = dl + (xl * m.vol * pl - dl) * m.mix;
            xr = dr + (xr * m.vol * pr - dr) * m.mix;
        }

        float el = 0, er = 0;
        if (lane == fxEcho) processEcho (dl * w, dr * w, el, er);

        l = dl + (xl - dl) * w + el * p.ecMix;
        r = dr + (xr - dr) * w + er * p.ecMix;
    }

    void processLive (int lane, Lane& ln, float inL, float inR, float& oL, float& oR)
    {
        switch (lane)
        {
            case fxFilter:
            {
                float cut = p.flFrom;
                if (auto* s = activeSeg (ln)) cut = p.flFrom * std::pow (p.flTo / p.flFrom, progress (*s));
                cut = clampf (cut, 20.0f, 0.45f * (float) sr);
                const float g = std::tan (kPi * cut / (float) sr);
                const float k = 2.0f - 1.85f * p.flReso;
                oL = svf[0].process (inL, g, k, p.flType);
                oR = svf[1].process (inR, g, k, p.flType);
                break;
            }
            case fxPitch:
            {
                float semis = 0.0f;
                if (auto* s = activeSeg (ln)) semis = p.psFrom + (p.psTo - p.psFrom) * progress (*s);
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
                    ln.h.read ((double) now - (double) (ph * G) - 2.0, now, l, r);
                    sl += l * w * w; srr += r * w * w;
                }
                oL = inL + (sl - inL) * p.psMix;
                oR = inR + (srr - inR) * p.psMix;
                break;
            }
            case fxFreqShift:
            {
                float hz = p.fsFrom;
                if (auto* s = activeSeg (ln)) hz = p.fsFrom + (p.fsTo - p.fsFrom) * progress (*s);
                fsPhase += hz / (float) sr;
                fsPhase -= std::floor (fsPhase);
                const float c = std::cos (2.0f * kPi * fsPhase), sn = std::sin (2.0f * kPi * fsPhase);
                float re, im;
                hil[0].process (inL, re, im); const float sl = re * c + im * sn;
                hil[1].process (inR, re, im); const float sr2 = re * c + im * sn;
                oL = inL + (sl - inL) * p.fsMix;
                oR = inR + (sr2 - inR) * p.fsMix;
                break;
            }
            case fxComb:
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
                    wv = wv / (1.0f + 0.1f * std::fabs (wv));
                    comb[c][(size_t) cw] = wv;
                    const float wet = y * (1.0f - p.cbFb * 0.85f) * 1.5f;
                    (c == 0 ? oL : oR) = in + (wet - in) * p.cbMix;
                }
                cw = (cw + 1) & cmask;
                break;
            }
            case fxPhaser:
            {
                const int stages = kPhStages[std::clamp (p.phStages, 0, 3)];
                const float split = kBassHz[std::clamp (p.phBass, 0, 3)];
                const float gs = split > 0 ? std::tan (kPi * split / (float) sr) : 0.0f;
                for (int c = 0; c < 2; ++c)
                {
                    const float x = c == 0 ? inL : inR;
                    const float lfo = modLfo (p.phRate, p.phWave, p.phPhase + (c == 1 ? 0.5f * p.phOffset : 0.0f), ln);
                    const float f = clampf (p.phSpectrum * std::exp2 (p.phDepth * 3.0f * lfo), 20.0f, 0.45f * (float) sr);
                    const float t = std::tan (kPi * f / (float) sr);
                    const float a = (t - 1.0f) / (t + 1.0f);
                    const float low = split > 0 ? phSplit[c].process (x, gs, 1.414f, 0) : 0.0f;
                    const float high = x - low;
                    float v = high + p.phFb * phLast[c] / (1.0f + 0.5f * std::fabs (phLast[c]));
                    for (int k = 0; k < stages; ++k)
                    {
                        const float y = a * v + phZ[c][k];
                        phZ[c][k] = v - a * y;
                        v = y;
                    }
                    phLast[c] = v;
                    (c == 0 ? oL : oR) = low + high + (v - high) * p.phMix;
                }
                break;
            }
            case fxFlanger:
            {
                const float split = kBassHz[std::clamp (p.fgBass, 0, 3)];
                const float gs = split > 0 ? std::tan (kPi * split / (float) sr) : 0.0f;
                const float dcR = 1.0f - 2.0f * kPi * 10.0f / (float) sr;
                for (int c = 0; c < 2; ++c)
                {
                    const float x = c == 0 ? inL : inR;
                    const float lfo = modLfo (p.fgRate, p.fgWave, p.fgPhase + (c == 1 ? 0.5f * p.fgOffset : 0.0f), ln);
                    const float ms = std::max (0.05f, p.fgDelay + p.fgDepth * (0.5f + 0.5f * lfo));
                    const float d = clampf (ms * 0.001f * (float) sr + 1.0f, 1.0f, (float) (fmask - 4));
                    // lettura cubica dalla linea di ritardo ("nastro B")
                    const float pos = (float) fw - d + (float) (fmask + 1);
                    const int ip = (int) pos; const float fr = pos - (float) ip;
                    auto& b = flBuf[c];
                    const float xm1 = b[(size_t) ((ip - 1) & fmask)], x0 = b[(size_t) (ip & fmask)];
                    const float x1 = b[(size_t) ((ip + 1) & fmask)], x2 = b[(size_t) ((ip + 2) & fmask)];
                    const float cc = (x1 - xm1) * 0.5f, vv = x0 - x1, wv = cc + vv;
                    const float aa = wv + vv + (x2 - x0) * 0.5f, bb = wv + aa;
                    float wet = (((aa * fr) - bb) * fr + cc) * fr + x0;
                    const float wetRaw = wet;
                    if (p.fgDrive > 0.0f) // seconda armonica, senza DC
                    {
                        const float h2 = wet * wet * p.fgDrive * 0.8f;
                        const float dc = h2 - fgDcX[c] + dcR * fgDcY[c];
                        fgDcX[c] = h2; fgDcY[c] = dc;
                        wet += dc;
                    }
                    const float low = split > 0 ? fgSplit[c].process (x, gs, 1.414f, 0) : 0.0f;
                    const float high = x - low;
                    const float fbv = p.fgFb * fgLast[c];
                    b[(size_t) fw] = high + fbv / (1.0f + 0.4f * std::fabs (fbv));
                    fgLast[c] = wetRaw;
                    const float m = clampf (p.fgMix + p.fgAutomix * lfo, -1.0f, 1.0f);
                    (c == 0 ? oL : oR) = low + (high + m * wet) / (1.0f + 0.5f * std::fabs (m));
                }
                fw = (fw + 1) & fmask;
                break;
            }
            case fxStretch:
            {
                const float x = 0.5f * (std::fabs (inL) + std::fabs (inR));
                env = x > env ? x + (env - x) * envAtk : x + (env - x) * envRel;
                break;
            }
            default: break;
        }
    }

    float modLfo (int rateIdx, int wave, float phaseOffset, const Lane& ln) const
    {
        double ph;
        const int ri = std::clamp (rateIdx, 0, kNumModRates - 1);
        if (ri == 0) { const Segment* s = activeSeg (ln); ph = s ? progress (*s) : 0.0; }
        else ph = ppq / kModRateBeats[ri];
        ph += phaseOffset;
        ph -= std::floor (ph);
        const float f = (float) ph;
        switch (wave)
        {
            case 1:  return 1.0f - 4.0f * std::fabs (f - 0.5f);
            case 2:  return 2.0f * f - 1.0f;
            case 3:  return 1.0f - 2.0f * f;
            default: return -std::cos (2.0f * kPi * f);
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
        echo[0][(size_t) ew] = 0.5f * (inL + inR) + p.ecFb * ecLp[1];
        echo[1][(size_t) ew] = p.ecFb * ecLp[0];
        ew = (ew + 1) % size;
        oL = dl; oR = dr;
    }

    // ---------------------------------------------------------------- effetti a buffer
    void evalSeg (int lane, Segment& s, const Lane& ln, float inL, float inR, float liveL, float liveR, float& oL, float& oR)
    {
        const double t = (double) (now - s.s0);
        const double prog = std::clamp ((ppq - s.startPpq) / s.lenB, 0.0, 1.0);
        const History& h = ln.h;

        switch (lane)
        {
            case fxRetrig:
            {
                // Initial speed -> Final speed nel tempo di Transition, quantizzato col Timing Mode
                if (s.rtLen <= 0.0 || t >= s.rtStart + s.rtLen)
                {
                    if (s.rtLen > 0.0) { s.rtStart += s.rtLen; ++s.rtK; }
                    const double trans = std::max (1.0, (double) p.rtTrans * s.L);
                    const double pp = std::min (1.0, s.rtStart / trans);
                    const double b = std::exp (std::log ((double) p.rtInit) + (std::log ((double) p.rtFinal) - std::log ((double) p.rtInit)) * pp);
                    s.rtLen = std::max (16.0, quantizeBeats (b, p.rtMode) * beatS);
                }
                const double u = t - s.rtStart;
                double off = u;
                if (s.rtK > 0 && p.rtPitch != 0.0f)
                    off = std::fmod (u * std::exp2 (p.rtPitch * prog / 12.0), s.rtLen);
                h.read ((double) s.s0 + off, now, oL, oR);
                const float g = (float) (1.0 - p.rtDecay * (s.rtK > 0 ? u / s.rtLen : 0.0)) * edge (u, s.rtLen);
                oL *= g; oR *= g;
                return;
            }
            case fxShuffle:
            {
                auto makeSlice = [&] (double start) -> Slice
                {
                    Slice sl;
                    sl.start = start;
                    const double lo = std::min (p.shMin, p.shMax), hi = std::max (p.shMin, p.shMax);
                    const double b = std::exp (std::log (lo) + (std::log (hi) - std::log (lo)) * rng.uni());
                    sl.len = std::max (32.0, quantizeBeats (b, p.shMode) * beatS);
                    sl.shuf = rng.uni() < p.shShuffle;
                    if (sl.shuf)
                    {
                        const double absStart = (double) s.s0 + start;
                        if (s.haveLast && rng.uni() < p.shRepeat)
                            sl.src = s.lastSrc;
                        else
                        {
                            const double maxBack = std::max (sl.len, std::min ((double) p.shRange * beatS, 0.4 * (double) h.size - sl.len));
                            const double back = sl.len + rng.uni() * (maxBack - sl.len);
                            sl.src = absStart - back;
                        }
                        sl.rev = rng.uni() < p.shRev;
                        s.lastSrc = sl.src; s.haveLast = true;
                    }
                    return sl;
                };
                if (! s.shInit)
                {
                    s.shInit = true;
                    s.sc = makeSlice (0.0);
                    s.sn = makeSlice (s.sc.len);
                }
                while (t >= s.sc.start + s.sc.len)
                {
                    s.scPrevShuf = s.sc.shuf;
                    s.sc = s.sn;
                    s.sn = makeSlice (s.sc.start + s.sc.len);
                }
                const double u = t - s.sc.start;
                if (! s.sc.shuf) { oL = inL; oR = inR; }
                else h.read (s.sc.rev ? s.sc.src + s.sc.len - 1.0 - u : s.sc.src + u, now, oL, oR);
                // dissolvenze solo dove serve (niente buchi tra fette dritte)
                const double fadeN = std::min (0.0015 * sr, s.sc.len * 0.25);
                float g = 1.0f;
                if ((s.sc.shuf || s.scPrevShuf) && u < fadeN) g = (float) (u / fadeN);
                if ((s.sc.shuf || s.sn.shuf) && s.sc.len - u < fadeN) g = std::min (g, (float) ((s.sc.len - u) / fadeN));
                oL *= g; oR *= g;
                return;
            }
            case fxStretch:
            {
                const double speed = std::max (0.01, (double) p.stSpeed);
                if (p.stMode == 1) { h.read ((double) s.s0 + t * speed, now, oL, oR); return; } // tape
                const double baseG = std::max (64.0, p.stGrain * 0.001 * sr);
                if (! s.gInit)
                {
                    s.gInit = true;
                    s.gOffset = baseG * 1.5;
                    s.gAct = 0;
                    s.gStart[0] = 0; s.gAnchor[0] = (double) s.s0 - s.gOffset;
                    s.gStart[1] = -1e9; s.gAnchor[1] = s.gAnchor[0];
                    s.gNext = baseG; s.gFade = std::max (32.0, p.stSmooth * baseG * 0.5);
                }
                if (t >= s.gNext)
                {
                    double G = baseG * (1.0 + p.stJitter * 1.5 * (rng.uni() - 0.5));
                    G *= std::exp2 (p.stGmDepth * 2.0 * std::min (1.0f, env * 2.0f));
                    G = std::max (64.0, G);
                    s.gAct = 1 - s.gAct;
                    s.gStart[s.gAct] = t;
                    s.gAnchor[s.gAct] = (double) s.s0 + t * speed - s.gOffset;
                    s.gFade = std::max (32.0, p.stSmooth * G * 0.5);
                    s.gNext = t + G;
                }
                const int A = s.gAct, B = 1 - s.gAct;
                float al, ar;
                h.read (s.gAnchor[A] + (t - s.gStart[A]), now, al, ar);
                const double fu = t - s.gStart[A];
                if (fu < s.gFade && s.gStart[B] > -1e8)
                {
                    float bl, br;
                    h.read (s.gAnchor[B] + (t - s.gStart[B]), now, bl, br);
                    const float x = (float) (fu / s.gFade);
                    const float ga = std::sin (0.5f * kPi * x), gb = std::cos (0.5f * kPi * x);
                    oL = al * ga + bl * gb; oR = ar * ga + br * gb;
                }
                else { oL = al; oR = ar; }
                return;
            }
            case fxReverse:
                h.read ((double) s.s0 - 1.0 - t * std::max (0.25, (double) p.rvSpeed), now, oL, oR);
                return;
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
                else off = t < T ? T / (c + 1.0) * std::pow (t / T, c + 1.0) : T / (c + 1.0) + (t - T);
                h.read ((double) s.s0 + off, now, oL, oR);
                oL *= g; oR *= g;
                return;
            }
            case fxLooper:
            {
                const double len = std::min (kLpLenBeats[std::clamp (p.lpLen, 0, 5)] * beatS, (double) h.size / 3.0);
                const double X = std::min (len * 0.25, 0.005 * sr);
                const double u = std::fmod (t, len);
                const double base = (double) s.s0 - len + u;
                h.read (base, now, oL, oR);
                if (u > len - X)
                {
                    const float a = (float) ((u - (len - X)) / X);
                    float l2, r2;
                    h.read (base - len, now, l2, r2);
                    oL += (l2 - oL) * a; oR += (r2 - oR) * a;
                }
                return;
            }
            case fxGater:
            {
                const double gs = std::max (32.0, kGtDivBeats[std::clamp (p.gtDiv, 0, 4)] * beatS);
                const double ph = std::fmod (t / gs, 1.0);
                const double w = p.gtWidth;
                const double e = std::max (0.0006 * sr / gs, p.gtSmooth * 0.5 * std::min (w, 1.0 - w));
                const double g = ph < w ? std::min (1.0, std::min (ph / e, (w - ph) / e)) : 0.0;
                oL = inL * (float) g; oR = inR * (float) g;
                return;
            }
            case fxEcho:
                oL = inL; oR = inR;
                return;
            default: // effetti live
                oL = liveL; oR = liveR;
                (void) prog;
                return;
        }
    }

    Params p;
    double sr = 48000.0, beatS = 24000.0, ppq = 0.0;
    int64_t now = 0, curStepIdx = INT64_MIN, curBeat = INT64_MIN;
    int lastBin = -1, fadeLen = 1;
    Lane lanes[kNumFx];
    Rng rng;
    SVF svf[2];
    Hilbert hil[2];
    std::vector<float> comb[2], echo[2];
    int cmask = 0, cw = 0, ew = 0;
    float combLp[2] {}, ecLp[2] {};
    float fsPhase = 0, pitchPhase = 0, env = 0, envAtk = 0.99f, envRel = 0.999f;
    float mixS = 1, gainS = 1, smoothC = 0.99f;
    Limiter limiter;
    int64_t maxAge = 1 << 18;
    int arrVersion = -1;
    float phZ[2][42] {}, phLast[2] {};
    SVF phSplit[2], fgSplit[2];
    std::vector<float> flBuf[2];
    int fmask = 0, fw = 0;
    float fgLast[2] {}, fgDcX[2] {}, fgDcY[2] {};
};
} // namespace pg
