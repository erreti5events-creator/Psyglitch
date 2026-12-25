#include "PsyGlitchProcessor.h"
#include "PsyGlitchEditor.h"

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
    addC (l, "stepDiv", "Step Size", arr (kStepDivNames, 3), 1);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "patLen", 1 }, "Pattern Length", 1, kMaxSteps, 16));
    addC (l, "pattern", "Pattern", { "A", "B", "C", "D" }, 0);
    addF (l, "chance",  "Chance", 0.0f, 1.0f, 1.0f, fmtPct);
    addF (l, "density", "Random Density", 0.0f, 1.0f, 0.45f, fmtPct);
    addB (l, "tie",     "Tie Steps", true);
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
    using namespace pg;
    auto B = [] (int fx) { return 1u << fx; };
    // A: break classico; B: retrig + shuffle stratificati; C: alieno
    const uint32_t a[16] = { 0, 0, 0, 0, B (fxRetrig), B (fxRetrig) | B (fxFilter), 0, B (fxShuffle),
                             0, B (fxGater), B (fxGater) | B (fxPitch), 0, B (fxStretch), B (fxStretch), B (fxTape), B (fxTape) };
    const uint32_t b[16] = { B (fxRetrig), 0, B (fxRetrig), 0, B (fxShuffle), B (fxShuffle), B (fxShuffle) | B (fxEcho), B (fxShuffle),
                             B (fxLooper) | B (fxPhaser), B (fxLooper) | B (fxPhaser), B (fxLooper) | B (fxFilter), B (fxLooper) | B (fxFilter),
                             B (fxRetrig) | B (fxPitch), B (fxRetrig) | B (fxPitch), B (fxTape), B (fxTape) };
    const uint32_t c[16] = { B (fxFreqShift), B (fxFreqShift), B (fxFlanger), B (fxFlanger), B (fxComb), B (fxComb) | B (fxGater), 0, 0,
                             B (fxPitch) | B (fxStretch), B (fxPitch) | B (fxStretch), B (fxPitch), B (fxPitch),
                             B (fxEcho), 0, B (fxFilter) | B (fxReverse), B (fxFilter) | B (fxReverse) };
    for (int s = 0; s < 16; ++s) { setMask (0, s, a[s]); setMask (1, s, b[s]); setMask (2, s, c[s]); }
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

void PsyGlitchProcessor::readParams()
{
    auto v  = [this] (const String& id) { return apvts.getRawParameterValue (id)->load(); };
    auto iv = [&] (const String& id) { return (int) std::lround (v (id)); };
    auto bv = [&] (const String& id) { return v (id) > 0.5f; };
    auto mm = [&] (pg::ModMix& m, const String& pre)
    {
        m.fType = iv (pre + "FType"); m.fFreq = v (pre + "FFreq"); m.fQ = v (pre + "FQ");
        m.mix = v (pre + "Mix"); m.pan = v (pre + "Pan"); m.vol = v (pre + "Vol");
    };
    auto& p = params;
    p.mix = v ("mix"); p.outDb = v ("outDb"); p.limiter = bv ("limiter");
    p.stepDiv = iv ("stepDiv"); p.patLen = iv ("patLen"); p.pattern = iv ("pattern"); p.chance = v ("chance");
    p.tie = bv ("tie"); p.liveFx = iv ("liveFx"); p.xfadeMs = v ("xfade");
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

void PsyGlitchProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    readParams();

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

    const int n = buffer.getNumSamples();
    float* L = buffer.getWritePointer (0);
    if (buffer.getNumChannels() > 1)
    {
        engine.process (L, buffer.getWritePointer (1), n, params, bpm, ppq, playing);
    }
    else
    {
        tmpR.assign (L, L + n);
        engine.process (L, tmpR.data(), n, params, bpm, ppq, playing);
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + tmpR[(size_t) i]);
    }
}

//==============================================================================
int PsyGlitchProcessor::currentPattern() const
{
    return jlimit (0, pg::kNumPatterns - 1, (int) std::lround (apvts.getRawParameterValue ("pattern")->load()));
}
int PsyGlitchProcessor::patternLength() const
{
    return jlimit (1, pg::kMaxSteps, (int) std::lround (apvts.getRawParameterValue ("patLen")->load()));
}

void PsyGlitchProcessor::clearPattern (int pat)
{
    for (int s = 0; s < pg::kMaxSteps; ++s) setMask (pat, s, 0u);
}

void PsyGlitchProcessor::copyPattern (int from, int to)
{
    for (int s = 0; s < pg::kMaxSteps; ++s) setMask (to, s, getMask (from, s));
}

// RANDOM: un effetto alla volta. LAYER: aggiunge un altro strato sopra (piu' effetti insieme)
void PsyGlitchProcessor::randomizePattern (int pat, bool addLayer)
{
    using namespace pg;
    const float weights[kNumFx] = { 3.0f, 2.5f, 1.6f, 1.0f, 1.2f, 1.2f, 1.5f, 1.2f, 0.9f, 0.7f, 0.6f, 0.8f, 0.9f, 0.5f };
    float total = 0.0f;
    for (float w : weights) total += w;
    const float density = apvts.getRawParameterValue ("density")->load();
    const int len = patternLength();

    if (! addLayer) clearPattern (pat);
    int s = 0;
    while (s < len)
    {
        if (random.nextFloat() < density)
        {
            float r = random.nextFloat() * total;
            int fx = 0;
            while (fx < kNumFx - 1 && r > weights[fx]) { r -= weights[fx]; ++fx; }
            const int run = 1 + (random.nextFloat() < 0.5f ? random.nextInt (3) : 0);
            for (int k = 0; k < run && s < len; ++k)
            {
                if (addLayer) setStep (pat, s, fx, true);
                else setMask (pat, s, 1u << fx);
                ++s;
            }
        }
        else ++s;
    }
}

//==============================================================================
void PsyGlitchProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("fmt", 3, nullptr);
    for (int p = 0; p < pg::kNumPatterns; ++p)
    {
        StringArray steps;
        for (int s = 0; s < pg::kMaxSteps; ++s) steps.add (String ((int) getMask (p, s)));
        state.setProperty ("mask" + String (p), steps.joinIntoString (","), nullptr);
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
            const bool oldFormat = (int) vt.getProperty ("fmt", 2) < 3; // v0.2: Echo era la lane 11
            for (int p = 0; p < pg::kNumPatterns; ++p)
            {
                const auto str = vt.getProperty ("mask" + String (p)).toString();
                if (str.isEmpty()) continue;
                StringArray steps;
                steps.addTokens (str, ",", "");
                for (int s = 0; s < pg::kMaxSteps && s < steps.size(); ++s)
                {
                    uint32_t m = (uint32_t) steps[s].getIntValue();
                    if (oldFormat && ((m >> 11) & 1u)) m = (m & ~(1u << 11)) | (1u << pg::fxEcho);
                    setMask (p, s, m & ((1u << pg::kNumFx) - 1u));
                }
            }
            apvts.replaceState (vt);
        }
}

AudioProcessorEditor* PsyGlitchProcessor::createEditor() { return new PsyGlitchEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PsyGlitchProcessor(); }
