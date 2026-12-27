#include "PsyGlitchProcessor.h"
#include "PsyGlitchEditor.h"
#include <cstring>
#include <cstdio>

using namespace juce;

namespace
{
using Layout = AudioProcessorValueTreeState::ParameterLayout;
using StrFn  = std::function<String (float, int)>;

String fmtPct (float v, int)  { return String (roundToInt (v * 100.0f)) + "%"; }
String fmtDb (float v, int)   { return String (v, 1) + " dB"; }
String fmtSt (float v, int)   { const float r = std::round (v * 10.0f) / 10.0f; return (r > 0 ? "+" : "") + String (r, 1) + " st"; }
String fmtHz (float v, int)   { return std::abs (v) < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz"; }
String fmtX (float v, int)    { return String (v, 2) + "x"; }
String fmtMs (float v, int)   { return v < 10.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; }
String fmtPan (float v, int)  { const int p = roundToInt (v * 100.0f); return p == 0 ? "C" : (p < 0 ? "L" + String (-p) : "R" + String (p)); }
String fmtVol (float v, int)  { return v <= 0.001f ? "-inf" : String (20.0f * std::log10 (v), 1) + " dB"; }
// durata in quarti -> valore di nota (es. 0.125 beat = 1/32)
String fmtNote (float beats, int)
{
    const float denom = 4.0f / beats;
    if (std::abs (denom - std::round (denom)) < 0.05f) return "1/" + String (roundToInt (denom));
    return "1/" + String (denom, 1);
}

StringArray arr (const char* const* names, int n) { StringArray a; for (int i = 0; i < n; ++i) a.add (names[i]); return a; }

void addF (Layout& l, const String& id, const String& name, float lo, float hi, float def, StrFn fn, float centre = 0.0f, bool symmetric = false)
{
    NormalisableRange<float> r (lo, hi);
    if (centre > lo && centre < hi) r.setSkewForCentre (centre);
    if (symmetric) r = NormalisableRange<float> (lo, hi, 0.0f, 0.4f, true);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction (fn)));
}
// parametro logaritmico in quarti (velocita' / durate stile Glitch 2)
void addBeats (Layout& l, const String& id, const String& name, float lo, float hi, float def)
{
    NormalisableRange<float> r (lo, hi,
        [] (float a, float b, float v) { return a * std::pow (b / a, v); },
        [] (float a, float b, float x) { return std::log (x / a) / std::log (b / a); });
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction (fmtNote)));
}
void addC (Layout& l, const String& id, const String& name, const StringArray& c, int def)
{
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def));
}
void addB (Layout& l, const String& id, const String& name, bool def)
{
    l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
}
void addModMix (Layout& l, const String& pre, const String& nm)
{
    addC (l, pre + "FType", nm + " Filter", { "Off", "LP", "HP", "BP", "BS" }, 0);
    addF (l, pre + "FFreq", nm + " Filter Freq", 20.0f, 20000.0f, 2000.0f, fmtHz, 1000.0f);
    addF (l, pre + "FQ",    nm + " Filter Q", 0.3f, 12.0f, 0.7f, [] (float v, int) { return String (v, 2); }, 1.5f);
    addF (l, pre + "Mix",   nm + " Mix", 0.0f, 1.0f, 1.0f, fmtPct);
    addF (l, pre + "Pan",   nm + " Pan", -1.0f, 1.0f, 0.0f, fmtPan);
    addF (l, pre + "Vol",   nm + " Volume", 0.0f, 2.0f, 1.0f, fmtVol, 1.0f);
}
const StringArray timing { "Free", "Even", "Triplet", "Dotted" };
} // namespace

AudioProcessorValueTreeState::ParameterLayout PsyGlitchProcessor::createLayout()
{
    using namespace pg;
    Layout l;
    StringArray live { "Off" };
    for (auto* n : kFxNames) live.add (n);

    // globali
    addF (l, "mix",     "Mix", 0.0f, 1.0f, 1.0f, fmtPct);
    addF (l, "outDb",   "Output", -24.0f, 6.0f, 0.0f, fmtDb);
    addB (l, "limiter", "Safe Limiter", true);
    addF (l, "density", "Random Density", 0.0f, 1.0f, 0.45f, fmtPct);
    addC (l, "liveFx",  "Live FX", live, 0);
    addF (l, "xfade",   "Crossfade", 0.5f, 20.0f, 4.0f, fmtMs, 4.0f);

    // Retrigger (stile Glitch 2)
    addC (l, "rtMode",  "Retrig Timing", timing, 1);
    addBeats (l, "rtInit",  "Retrig Initial Speed", 1.0f / 64.0f, 1.0f, 0.125f);
    addBeats (l, "rtFinal", "Retrig Final Speed", 1.0f / 64.0f, 1.0f, 0.125f);
    addF (l, "rtTrans", "Retrig Transition", 0.0f, 1.0f, 1.0f, fmtPct);
    addF (l, "rtDecay", "Retrig Decay", 0.0f, 1.0f, 0.0f, fmtPct);
    addF (l, "rtPitch", "Retrig Pitch", -24.0f, 24.0f, 0.0f, fmtSt);
    addModMix (l, "rt", "Retrig");

    // Shuffler
    addC (l, "shMode",    "Shuffle Timing", timing, 1);
    addBeats (l, "shMin", "Shuffle Min Time", 1.0f / 64.0f, 2.0f, 0.125f);
    addBeats (l, "shMax", "Shuffle Max Time", 1.0f / 64.0f, 2.0f, 0.5f);
    addF (l, "shRange",   "Shuffle Range", 0.25f, 8.0f, 2.0f, [] (float v, int) { return String (v, 2) + " beat"; }, 2.0f);
    addF (l, "shShuffle", "Shuffle Amount", 0.0f, 1.0f, 0.7f, fmtPct);
    addF (l, "shRepeat",  "Shuffle Repeat", 0.0f, 1.0f, 0.25f, fmtPct);
    addF (l, "shRev",     "Shuffle Reverse", 0.0f, 1.0f, 0.25f, fmtPct);
    addModMix (l, "sh", "Shuffle");

    // Stretcher
    addC (l, "stMode",    "Stretch Mode", { "Grain", "Tape" }, 0);
    addF (l, "stSpeed",   "Stretch Speed", 0.05f, 2.0f, 0.5f, fmtX, 0.5f);
    addF (l, "stGrain",   "Stretch Grain Size", 5.0f, 250.0f, 60.0f, fmtMs, 50.0f);
    addF (l, "stJitter",  "Stretch Jitter", 0.0f, 1.0f, 0.2f, fmtPct);
    addF (l, "stSmooth",  "Stretch Smoothing", 0.0f, 1.0f, 0.6f, fmtPct);
    addF (l, "stGmDepth", "Stretch GM Depth", -1.0f, 1.0f, 0.0f, fmtPct);
    addF (l, "stGmAtk",   "Stretch GM Attack", 0.1f, 100.0f, 5.0f, fmtMs, 10.0f);
    addF (l, "stGmRel",   "Stretch GM Release", 5.0f, 1000.0f, 150.0f, fmtMs, 150.0f);
    addModMix (l, "st", "Stretch");

    addF (l, "rvSpeed", "Reverse Speed", 0.25f, 2.0f, 1.0f, fmtX, 1.0f);
    addF (l, "tpTime",  "Tape Time", 0.05f, 1.0f, 0.6f, fmtPct);
    addF (l, "tpCurve", "Tape Curve", 0.3f, 3.0f, 1.5f, [] (float v, int) { return String (v, 2); }, 1.0f);
    addC (l, "tpMode",  "Tape Mode", { "Stop", "Start" }, 0);
    addC (l, "lpLen",   "Loop Length", arr (kLpLenNames, 6), 2);
    addC (l, "gtDiv",    "Gate Rate", arr (kGtDivNames, 5), 1);
    addF (l, "gtWidth",  "Gate Width", 0.05f, 0.95f, 0.5f, fmtPct);
    addF (l, "gtSmooth", "Gate Smooth", 0.0f, 1.0f, 0.3f, fmtPct);
    addC (l, "flType",  "Filter Type", { "LP", "HP", "BP" }, 0);
    addF (l, "flFrom",  "Filter From", 20.0f, 20000.0f, 8000.0f, fmtHz, 700.0f);
    addF (l, "flTo",    "Filter To", 20.0f, 20000.0f, 300.0f, fmtHz, 700.0f);
    addF (l, "flReso",  "Filter Reso", 0.0f, 1.0f, 0.4f, fmtPct);
    addF (l, "psFrom",  "Pitch From", -24.0f, 24.0f, 0.0f, fmtSt);
    addF (l, "psTo",    "Pitch To", -24.0f, 24.0f, 12.0f, fmtSt);
    addF (l, "psMix",   "Pitch Mix", 0.0f, 1.0f, 1.0f, fmtPct);
    addF (l, "fsFrom",  "Shift From", -2000.0f, 2000.0f, 150.0f, fmtHz, 0.0f, true);
    addF (l, "fsTo",    "Shift To", -2000.0f, 2000.0f, -400.0f, fmtHz, 0.0f, true);
    addF (l, "fsMix",   "Shift Mix", 0.0f, 1.0f, 1.0f, fmtPct);
    addF (l, "cbFreq",  "Comb Freq", 30.0f, 2000.0f, 220.0f, fmtHz, 300.0f);
    addF (l, "cbFb",    "Comb Feedback", 0.0f, 0.97f, 0.85f, fmtPct);
    addF (l, "cbDamp",  "Comb Damp", 0.0f, 1.0f, 0.3f, fmtPct);
    addF (l, "cbMix",   "Comb Mix", 0.0f, 1.0f, 0.7f, fmtPct);
    // Phaser (stile Uhbik-P)
    const StringArray bass { "Off", "Low", "Mid", "High" };
    const StringArray waves { "Sine", "Triangle", "Saw Up", "Saw Down" };
    addC (l, "phStages",   "Phaser Stages", { "6", "14", "28", "42" }, 1);
    addF (l, "phSpectrum", "Phaser Spectrum", 40.0f, 10000.0f, 800.0f, fmtHz, 800.0f);
    addF (l, "phDepth",    "Phaser Depth", 0.0f, 1.0f, 0.6f, fmtPct);
    addF (l, "phFb",       "Phaser Feedback", -0.95f, 0.95f, 0.3f, fmtPct);
    addF (l, "phMix",      "Phaser Mix", 0.0f, 1.0f, 0.5f, fmtPct);
    addC (l, "phBass",     "Phaser Bass Sanctuary", bass, 1);
    addC (l, "phRate",     "Phaser Rate", arr (kModRateNames, kNumModRates), 5);
    addC (l, "phWave",     "Phaser Wave", waves, 0);
    addF (l, "phPhase",    "Phaser Phase", 0.0f, 1.0f, 0.0f, [] (float v, int) { return String (roundToInt (v * 360.0f)) + " deg"; });
    addF (l, "phOffset",   "Phaser Stereo Offset", 0.0f, 1.0f, 0.25f, [] (float v, int) { return String (roundToInt (v * 180.0f)) + " deg"; });

    // Flanger (stile Uhbik-F)
    addF (l, "fgDepth",   "Flanger Depth", 0.0f, 20.0f, 4.0f, fmtMs, 4.0f);
    addF (l, "fgDelay",   "Flanger Delay", 0.0f, 10.0f, 0.5f, fmtMs, 2.0f);
    addF (l, "fgMix",     "Flanger Mix", -1.0f, 1.0f, 1.0f, [] (float v, int) { const int p = roundToInt (v * 100.0f); return (p > 0 ? "+" : "") + String (p) + "%"; });
    addF (l, "fgAutomix", "Flanger Automix", -1.0f, 1.0f, 0.0f, [] (float v, int) { const int p = roundToInt (v * 100.0f); return (p > 0 ? "+" : "") + String (p) + "%"; });
    addF (l, "fgFb",      "Flanger Feedback", -0.95f, 0.95f, 0.5f, fmtPct);
    addF (l, "fgDrive",   "Flanger Drive", 0.0f, 1.0f, 0.0f, fmtPct);
    addC (l, "fgBass",    "Flanger Bass Sanctuary", bass, 1);
    addC (l, "fgRate",    "Flanger Rate", arr (kModRateNames, kNumModRates), 0);
    addC (l, "fgWave",    "Flanger Wave", waves, 1);
    addF (l, "fgPhase",   "Flanger Phase", 0.0f, 1.0f, 0.0f, [] (float v, int) { return String (roundToInt (v * 360.0f)) + " deg"; });
    addF (l, "fgOffset",  "Flanger Stereo Offset", 0.0f, 1.0f, 0.25f, [] (float v, int) { return String (roundToInt (v * 180.0f)) + " deg"; });

    addC (l, "ecDiv",   "Echo Time", arr (kEcDivNames, 6), 1);
    addF (l, "ecFb",    "Echo Feedback", 0.0f, 0.9f, 0.5f, fmtPct);
    addF (l, "ecTone",  "Echo Tone", 0.0f, 1.0f, 0.5f, fmtPct);
    addF (l, "ecMix",   "Echo Mix", 0.0f, 1.0f, 0.6f, fmtPct);
    return l;
}

//==============================================================================
PsyGlitchProcessor::PsyGlitchProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (prm))
        {
            const std::string id = rp->getParameterID().toStdString();
            rawMap[id] = apvts.getRawParameterValue (rp->getParameterID());
            paramMap[id] = rp;
        }
    for (auto& b : arrBuf) b = std::make_unique<pg::Arrangement>();

    // esempio iniziale: un piccolo break nelle prime 4 battute
    using namespace pg;
    tl.blocks[fxRetrig]  = { { 3.0, 0.5 }, { 7.5, 0.5 } };
    tl.blocks[fxShuffle] = { { 11.0, 1.0 } };
    tl.blocks[fxFilter]  = { { 12.0, 4.0 } };
    tl.blocks[fxStretch] = { { 14.0, 1.0 } };
    tl.blocks[fxTape]    = { { 15.0, 1.0 } };
    tl.blocks[fxFlanger] = { { 4.0, 4.0 } };
    TimelineModel::Auto a; a.lane = fxFilter; a.param = 0; a.pts = { { 12.0, 0.95f }, { 16.0, 0.35f } };
    tl.autos.push_back (a);
    tl.expanded[fxFilter] = true;
    publish();
}

bool PsyGlitchProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::stereo() && out != AudioChannelSet::mono()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void PsyGlitchProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate);
    setLatencySamples (engine.latency());
}

//============================================================================== parametri
float PsyGlitchProcessor::getP (const char* id) const
{
    for (int i = 0; i < nOverrides; ++i)
        if (std::strcmp (overrides[i].id, id) == 0) return overrides[i].v;
    const auto it = rawMap.find (id);
    return it != rawMap.end() ? it->second->load() : 0.0f;
}

void PsyGlitchProcessor::readParams (pg::Params& p) const
{
    auto v  = [this] (const char* id) { return getP (id); };
    auto iv = [&] (const char* id) { return (int) std::lround (v (id)); };
    auto bv = [&] (const char* id) { return v (id) > 0.5f; };
    auto mm = [&] (pg::ModMix& m, const char* pre)
    {
        char b[24];
        std::snprintf (b, sizeof (b), "%sFType", pre); m.fType = iv (b);
        std::snprintf (b, sizeof (b), "%sFFreq", pre); m.fFreq = v (b);
        std::snprintf (b, sizeof (b), "%sFQ", pre);    m.fQ = v (b);
        std::snprintf (b, sizeof (b), "%sMix", pre);   m.mix = v (b);
        std::snprintf (b, sizeof (b), "%sPan", pre);   m.pan = v (b);
        std::snprintf (b, sizeof (b), "%sVol", pre);   m.vol = v (b);
    };
    p.mix = v ("mix"); p.outDb = v ("outDb"); p.limiter = bv ("limiter");
    p.liveFx = iv ("liveFx"); p.xfadeMs = v ("xfade");
    p.rtMode = iv ("rtMode"); p.rtInit = v ("rtInit"); p.rtFinal = v ("rtFinal"); p.rtTrans = v ("rtTrans");
    p.rtDecay = v ("rtDecay"); p.rtPitch = v ("rtPitch"); mm (p.rtM, "rt");
    p.shMode = iv ("shMode"); p.shMin = v ("shMin"); p.shMax = v ("shMax"); p.shRange = v ("shRange");
    p.shShuffle = v ("shShuffle"); p.shRepeat = v ("shRepeat"); p.shRev = v ("shRev"); mm (p.shM, "sh");
    p.stMode = iv ("stMode"); p.stSpeed = v ("stSpeed"); p.stGrain = v ("stGrain"); p.stJitter = v ("stJitter");
    p.stSmooth = v ("stSmooth"); p.stGmDepth = v ("stGmDepth"); p.stGmAtk = v ("stGmAtk"); p.stGmRel = v ("stGmRel"); mm (p.stM, "st");
    p.rvSpeed = v ("rvSpeed");
    p.tpTime = v ("tpTime"); p.tpCurve = v ("tpCurve"); p.tpMode = iv ("tpMode");
    p.lpLen = iv ("lpLen");
    p.gtDiv = iv ("gtDiv"); p.gtWidth = v ("gtWidth"); p.gtSmooth = v ("gtSmooth");
    p.flType = iv ("flType"); p.flFrom = v ("flFrom"); p.flTo = v ("flTo"); p.flReso = v ("flReso");
    p.psFrom = v ("psFrom"); p.psTo = v ("psTo"); p.psMix = v ("psMix");
    p.fsFrom = v ("fsFrom"); p.fsTo = v ("fsTo"); p.fsMix = v ("fsMix");
    p.cbFreq = v ("cbFreq"); p.cbFb = v ("cbFb"); p.cbDamp = v ("cbDamp"); p.cbMix = v ("cbMix");
    p.ecDiv = iv ("ecDiv"); p.ecFb = v ("ecFb"); p.ecTone = v ("ecTone"); p.ecMix = v ("ecMix");
    p.phStages = iv ("phStages"); p.phSpectrum = v ("phSpectrum"); p.phDepth = v ("phDepth"); p.phFb = v ("phFb");
    p.phMix = v ("phMix"); p.phBass = iv ("phBass"); p.phRate = iv ("phRate"); p.phWave = iv ("phWave");
    p.phPhase = v ("phPhase"); p.phOffset = v ("phOffset");
    p.fgDepth = v ("fgDepth"); p.fgDelay = v ("fgDelay"); p.fgMix = v ("fgMix"); p.fgAutomix = v ("fgAutomix");
    p.fgFb = v ("fgFb"); p.fgDrive = v ("fgDrive"); p.fgBass = iv ("fgBass"); p.fgRate = iv ("fgRate");
    p.fgWave = iv ("fgWave"); p.fgPhase = v ("fgPhase"); p.fgOffset = v ("fgOffset");
}

//============================================================================== audio
void PsyGlitchProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0) return;

    // nuova versione della timeline? (triple buffer, nessun lock)
    if (arrMiddle.load (std::memory_order_acquire) & 4)
        arrFront = arrMiddle.exchange (arrFront, std::memory_order_acq_rel) & 3;
    const pg::Arrangement* arr = arrBuf[arrFront].get();

    double bpm = currentBpm.load(), ppq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    currentBpm = bpm;
    hostPlaying = playing;
    const double beatS = 60.0 / jlimit (30.0, 400.0, bpm) * currentSampleRate.load();

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R == nullptr) { tmpR.assign (L, L + n); R = tmpR.data(); }

    // a pezzi da 64 campioni: le automazioni si aggiornano ~750 volte al secondo
    const int chunk = arr->nAuto > 0 ? 64 : n;
    for (int off = 0; off < n; off += chunk)
    {
        const int len = std::min (chunk, n - off);
        const double cppq = ppq + (double) off / beatS;
        nOverrides = 0;
        for (int a = 0; a < arr->nAuto && nOverrides < pg::kMaxAuto; ++a)
        {
            const auto& au = arr->autos[a];
            if (au.n <= 0) continue;
            const auto& defs = pg::autoParams (au.lane);
            if (au.param < 0 || au.param >= (int) defs.size()) continue;
            const auto it = paramMap.find (defs[(size_t) au.param].id);
            if (it == paramMap.end()) continue;
            overrides[nOverrides].id = defs[(size_t) au.param].id;
            overrides[nOverrides].v = it->second->convertFrom0to1 (jlimit (0.0f, 1.0f, pg::evalAuto (au, cppq)));
            ++nOverrides;
        }
        readParams (params);
        engine.process (L + off, R + off, len, params, bpm, cppq, playing, arr);
    }
    nOverrides = 0;

    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + tmpR[(size_t) i]);
}

//============================================================================== timeline
void PsyGlitchProcessor::normaliseLane (int lane)
{
    auto& v = tl.blocks[lane];
    v.erase (std::remove_if (v.begin(), v.end(), [] (const TimelineModel::Blk& b) { return b.len < 1.0e-3; }), v.end());
    std::sort (v.begin(), v.end(), [] (const auto& a, const auto& b) { return a.start < b.start; });
    std::vector<TimelineModel::Blk> out;
    for (auto& b : v)
    {
        if (! out.empty() && b.start <= out.back().start + out.back().len + 1.0e-9)
            out.back().len = std::max (out.back().len, b.start + b.len - out.back().start);
        else out.push_back (b);
    }
    v = out;
}

void PsyGlitchProcessor::publish()
{
    const ScopedLock sl (tlLock);
    auto& a = *arrBuf[arrBack];
    a.version = ++tlVersion;
    for (int l = 0; l < pg::kNumFx; ++l)
    {
        std::vector<TimelineModel::Blk> v = tl.blocks[l];
        std::sort (v.begin(), v.end(), [] (const auto& x, const auto& y) { return x.start < y.start; });
        int n = 0;
        for (auto& b : v)
        {
            if (b.len < 1.0e-3) continue;
            if (n > 0 && b.start <= a.blocks[l][n - 1].start + a.blocks[l][n - 1].len)
            {
                auto& last = a.blocks[l][n - 1];
                last.len = std::max (last.len, b.start + b.len - last.start);
            }
            else if (n < pg::kMaxBlocks) a.blocks[l][n++] = { b.start, b.len };
        }
        a.nBlocks[l] = n;
    }
    a.nAuto = 0;
    for (auto& au : tl.autos)
    {
        if (a.nAuto >= pg::kMaxAuto) break;
        auto& d = a.autos[a.nAuto++];
        d.lane = au.lane; d.param = au.param;
        auto pts = au.pts;
        std::sort (pts.begin(), pts.end(), [] (const auto& x, const auto& y) { return x.beat < y.beat; });
        d.n = std::min ((int) pts.size(), pg::kMaxPts);
        for (int i = 0; i < d.n; ++i) d.pts[i] = pts[(size_t) i];
    }
    arrBack = arrMiddle.exchange (arrBack | 4, std::memory_order_acq_rel) & 3;
}

void PsyGlitchProcessor::clearRange (double s, double len)
{
    const ScopedLock sl (tlLock);
    const double e = s + len;
    for (auto& v : tl.blocks)
    {
        std::vector<TimelineModel::Blk> out;
        for (auto& b : v)
        {
            const double bs = b.start, be = b.start + b.len;
            if (be <= s || bs >= e) { out.push_back (b); continue; }
            if (bs < s) out.push_back ({ bs, s - bs });
            if (be > e) out.push_back ({ e, be - e });
        }
        v = out;
    }
}

// RANDOM: un effetto alla volta sulla griglia da 1/16. LAYER: aggiunge uno strato sopra.
void PsyGlitchProcessor::randomizeRange (double start, double len, bool addLayer)
{
    using namespace pg;
    const float weights[kNumFx] = { 3.0f, 2.5f, 1.6f, 1.0f, 1.2f, 1.2f, 1.5f, 1.2f, 0.9f, 0.7f, 0.6f, 0.8f, 0.9f, 0.5f };
    float total = 0.0f;
    for (float w : weights) total += w;
    const float density = apvts.getRawParameterValue ("density")->load();
    if (! addLayer) clearRange (start, len);
    const ScopedLock sl (tlLock);
    const int steps = (int) std::round (len / 0.25);
    int s = 0;
    while (s < steps)
    {
        if (random.nextFloat() < density)
        {
            float r = random.nextFloat() * total;
            int fx = 0;
            while (fx < kNumFx - 1 && r > weights[fx]) { r -= weights[fx]; ++fx; }
            const int run = std::min (steps - s, 1 + (random.nextFloat() < 0.5f ? random.nextInt (3) : 0));
            tl.blocks[fx].push_back ({ start + s * 0.25, run * 0.25 });
            s += run;
        }
        else ++s;
    }
    for (int l = 0; l < kNumFx; ++l) normaliseLane (l);
}

//============================================================================== stato
void PsyGlitchProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("fmt", 4, nullptr);
    {
        const ScopedLock sl (tlLock);
        ValueTree t ("TIMELINE");
        for (int l = 0; l < pg::kNumFx; ++l)
        {
            String s;
            for (auto& b : tl.blocks[l]) s << String (b.start, 6) << ":" << String (b.len, 6) << ";";
            t.setProperty ("lane" + String (l), s, nullptr);
            t.setProperty ("exp" + String (l), tl.expanded[l], nullptr);
        }
        for (auto& au : tl.autos)
        {
            ValueTree a ("AUTO");
            a.setProperty ("lane", au.lane, nullptr);
            a.setProperty ("param", au.param, nullptr);
            String s;
            for (auto& pt : au.pts) s << String (pt.beat, 6) << ":" << String (pt.v, 5) << ";";
            a.setProperty ("pts", s, nullptr);
            t.appendChild (a, nullptr);
        }
        t.setProperty ("viewStart", tl.viewStart, nullptr);
        t.setProperty ("ppb", tl.ppb, nullptr);
        t.setProperty ("snap", tl.snap, nullptr);
        t.setProperty ("follow", tl.follow, nullptr);
        state.appendChild (t, nullptr);
    }
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PsyGlitchProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = ValueTree::fromXml (*xml);
            auto t = vt.getChildWithName ("TIMELINE");
            if (t.isValid())
            {
                const ScopedLock sl (tlLock);
                for (int l = 0; l < pg::kNumFx; ++l)
                {
                    tl.blocks[l].clear();
                    StringArray items; items.addTokens (t.getProperty ("lane" + String (l)).toString(), ";", "");
                    for (auto& it : items)
                        if (it.containsChar (':'))
                            tl.blocks[l].push_back ({ it.upToFirstOccurrenceOf (":", false, false).getDoubleValue(),
                                                      it.fromFirstOccurrenceOf (":", false, false).getDoubleValue() });
                    tl.expanded[l] = (bool) t.getProperty ("exp" + String (l), false);
                }
                tl.autos.clear();
                for (auto a : t)
                    if (a.hasType ("AUTO"))
                    {
                        TimelineModel::Auto au;
                        au.lane = jlimit (0, pg::kNumFx - 1, (int) a.getProperty ("lane", 0));
                        au.param = (int) a.getProperty ("param", 0);
                        StringArray items; items.addTokens (a.getProperty ("pts").toString(), ";", "");
                        for (auto& it : items)
                            if (it.containsChar (':'))
                                au.pts.push_back ({ it.upToFirstOccurrenceOf (":", false, false).getDoubleValue(),
                                                    (float) it.fromFirstOccurrenceOf (":", false, false).getDoubleValue() });
                        tl.autos.push_back (au);
                    }
                tl.viewStart = (double) t.getProperty ("viewStart", 0.0);
                tl.ppb = (double) t.getProperty ("ppb", 36.0);
                tl.snap = (int) t.getProperty ("snap", 4);
                tl.follow = (bool) t.getProperty ("follow", true);
                vt.removeChild (t, nullptr);
            }
            apvts.replaceState (vt);
            publish();
        }
}

AudioProcessorEditor* PsyGlitchProcessor::createEditor() { return new PsyGlitchEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PsyGlitchProcessor(); }
