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
String fmtMs (float v, int)   { return String (v, 1) + " ms"; }

StringArray arr (const char* const* names, int n) { StringArray a; for (int i = 0; i < n; ++i) a.add (names[i]); return a; }

void addF (Layout& l, const char* id, const char* name, float lo, float hi, float def, StrFn fn, float centre = 0.0f, bool symmetric = false)
{
    NormalisableRange<float> r (lo, hi);
    if (centre > lo && centre < hi) r.setSkewForCentre (centre);
    if (symmetric) r = NormalisableRange<float> (lo, hi, 0.0f, 0.4f, true);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction (fn)));
}
void addC (Layout& l, const char* id, const char* name, const StringArray& c, int def)
{
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def));
}
void addB (Layout& l, const char* id, const char* name, bool def)
{
    l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
}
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

    // effetti
    addC (l, "rtDiv",   "Retrig Rate", arr (kRtDivNames, 7), 1);
    addF (l, "rtPitch", "Retrig Pitch", -24.0f, 24.0f, 0.0f, fmtSt);
    addF (l, "rtDecay", "Retrig Decay", 0.0f, 1.0f, 0.0f, fmtPct);

    addC (l, "shDiv",   "Shuffle Slice", arr (kShDivNames, 4), 2);
    addF (l, "shRange", "Shuffle Range", 0.25f, 4.0f, 1.0f, [] (float v, int) { return String (v, 2) + " beat"; });
    addF (l, "shRev",   "Shuffle Reverse", 0.0f, 1.0f, 0.3f, fmtPct);

    addF (l, "stAmt",   "Stretch Amount", 1.0f, 8.0f, 2.0f, fmtX, 2.5f);
    addC (l, "stMode",  "Stretch Mode", { "Tape", "Grain" }, 0);

    addF (l, "rvSpeed", "Reverse Speed", 0.25f, 2.0f, 1.0f, fmtX, 1.0f);

    addF (l, "tpTime",  "Tape Time", 0.05f, 1.0f, 0.6f, fmtPct);
    addF (l, "tpCurve", "Tape Curve", 0.3f, 3.0f, 1.5f, [] (float v, int) { return String (v, 2); }, 1.0f);
    addC (l, "tpMode",  "Tape Mode", { "Stop", "Start" }, 0);

    addC (l, "gtDiv",    "Gate Rate", arr (kGtDivNames, 5), 1);
    addF (l, "gtWidth",  "Gate Width", 0.05f, 0.95f, 0.5f, fmtPct);
    addF (l, "gtSmooth", "Gate Smooth", 0.0f, 1.0f, 0.3f, fmtPct);

    addC (l, "lpLen",   "Loop Length", arr (kLpLenNames, 6), 2);

    addC (l, "flType",  "Filter Type", { "LP", "HP", "BP" }, 0);
    addF (l, "flFrom",  "Filter From", 20.0f, 20000.0f, 8000.0f, fmtHz, 700.0f);
    addF (l, "flTo",    "Filter To", 20.0f, 20000.0f, 300.0f, fmtHz, 700.0f);
    addF (l, "flReso",  "Filter Reso", 0.0f, 1.0f, 0.4f, fmtPct);

    addF (l, "fsFrom",  "Shift From", -2000.0f, 2000.0f, 150.0f, fmtHz, 0.0f, true);
    addF (l, "fsTo",    "Shift To", -2000.0f, 2000.0f, -400.0f, fmtHz, 0.0f, true);
    addF (l, "fsMix",   "Shift Mix", 0.0f, 1.0f, 1.0f, fmtPct);

    addF (l, "cbFreq",  "Comb Freq", 30.0f, 2000.0f, 220.0f, fmtHz, 300.0f);
    addF (l, "cbFb",    "Comb Feedback", 0.0f, 0.97f, 0.85f, fmtPct);
    addF (l, "cbDamp",  "Comb Damp", 0.0f, 1.0f, 0.3f, fmtPct);
    addF (l, "cbMix",   "Comb Mix", 0.0f, 1.0f, 0.7f, fmtPct);

    addF (l, "psFrom",  "Pitch From", -24.0f, 24.0f, 0.0f, fmtSt);
    addF (l, "psTo",    "Pitch To", -24.0f, 24.0f, 12.0f, fmtSt);
    addF (l, "psMix",   "Pitch Mix", 0.0f, 1.0f, 1.0f, fmtPct);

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
    // pattern di esempio
    const int a[16] = { -1, -1, -1, -1, fxRetrig, fxRetrig, -1, fxShuffle, -1, fxGater, fxGater, -1, fxStretch, fxStretch, fxTape, fxTape };
    const int b[16] = { fxRetrig, -1, fxRetrig, -1, fxShuffle, fxShuffle, fxShuffle, fxShuffle, fxLooper, fxLooper, fxLooper, fxLooper, fxPitch, fxPitch, fxTape, fxTape };
    const int c[16] = { fxFreqShift, fxFreqShift, -1, -1, fxComb, fxComb, -1, -1, fxPitch, fxPitch, fxPitch, fxPitch, fxEcho, -1, fxFilter, fxFilter };
    for (int s = 0; s < 16; ++s) { setStep (0, s, a[s]); setStep (1, s, b[s]); setStep (2, s, c[s]); }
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
    auto v  = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto iv = [&] (const char* id) { return (int) std::lround (v (id)); };
    auto bv = [&] (const char* id) { return v (id) > 0.5f; };
    auto& p = params;
    p.mix = v ("mix"); p.outDb = v ("outDb"); p.limiter = bv ("limiter");
    p.stepDiv = iv ("stepDiv"); p.patLen = iv ("patLen"); p.pattern = iv ("pattern"); p.chance = v ("chance");
    p.tie = bv ("tie"); p.liveFx = iv ("liveFx"); p.xfadeMs = v ("xfade");
    p.rtDiv = iv ("rtDiv"); p.rtPitch = v ("rtPitch"); p.rtDecay = v ("rtDecay");
    p.shDiv = iv ("shDiv"); p.shRange = v ("shRange"); p.shRev = v ("shRev");
    p.stAmt = v ("stAmt"); p.stMode = iv ("stMode");
    p.rvSpeed = v ("rvSpeed");
    p.tpTime = v ("tpTime"); p.tpCurve = v ("tpCurve"); p.tpMode = iv ("tpMode");
    p.gtDiv = iv ("gtDiv"); p.gtWidth = v ("gtWidth"); p.gtSmooth = v ("gtSmooth");
    p.lpLen = iv ("lpLen");
    p.flType = iv ("flType"); p.flFrom = v ("flFrom"); p.flTo = v ("flTo"); p.flReso = v ("flReso");
    p.fsFrom = v ("fsFrom"); p.fsTo = v ("fsTo"); p.fsMix = v ("fsMix");
    p.cbFreq = v ("cbFreq"); p.cbFb = v ("cbFb"); p.cbDamp = v ("cbDamp"); p.cbMix = v ("cbMix");
    p.psFrom = v ("psFrom"); p.psTo = v ("psTo"); p.psMix = v ("psMix");
    p.ecDiv = iv ("ecDiv"); p.ecFb = v ("ecFb"); p.ecTone = v ("ecTone"); p.ecMix = v ("ecMix");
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
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R == nullptr)
    {
        tmpR.assign ((size_t) n, 0.0f);
        std::copy (L, L + n, tmpR.begin());
        engine.process (L, tmpR.data(), n, params, bpm, ppq, playing);
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + tmpR[(size_t) i]);
    }
    else
    {
        engine.process (L, R, n, params, bpm, ppq, playing);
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
    for (int s = 0; s < pg::kMaxSteps; ++s) setStep (pat, s, -1);
}

void PsyGlitchProcessor::copyPattern (int from, int to)
{
    for (int s = 0; s < pg::kMaxSteps; ++s) setStep (to, s, getStep (from, s));
}

void PsyGlitchProcessor::randomizePattern (int pat)
{
    using namespace pg;
    // pesi pensati per i break hi-tech: tanti retrig/shuffle/stretch, alieni piu' rari
    const float weights[kNumFx] = { 3.0f, 2.5f, 1.5f, 1.0f, 1.2f, 1.5f, 1.2f, 1.0f, 0.7f, 0.6f, 0.9f, 0.5f };
    float total = 0.0f;
    for (float w : weights) total += w;
    const float density = apvts.getRawParameterValue ("density")->load();
    const int len = patternLength();

    clearPattern (pat);
    int s = 0;
    while (s < len)
    {
        if (random.nextFloat() < density)
        {
            float r = random.nextFloat() * total;
            int fx = 0;
            while (fx < kNumFx - 1 && r > weights[fx]) { r -= weights[fx]; ++fx; }
            int run = 1 + (random.nextFloat() < 0.5f ? random.nextInt (3) : 0);
            for (int k = 0; k < run && s < len; ++k) setStep (pat, s++, fx);
        }
        else
        {
            ++s;
        }
    }
}

//==============================================================================
void PsyGlitchProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    for (int p = 0; p < pg::kNumPatterns; ++p)
    {
        StringArray steps;
        for (int s = 0; s < pg::kMaxSteps; ++s) steps.add (String (getStep (p, s)));
        state.setProperty ("pattern" + String (p), steps.joinIntoString (","), nullptr);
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
            for (int p = 0; p < pg::kNumPatterns; ++p)
            {
                const auto str = vt.getProperty ("pattern" + String (p)).toString();
                if (str.isEmpty()) continue;
                StringArray steps;
                steps.addTokens (str, ",", "");
                for (int s = 0; s < pg::kMaxSteps && s < steps.size(); ++s)
                    setStep (p, s, jlimit (-1, pg::kNumFx - 1, steps[s].getIntValue()));
            }
            apvts.replaceState (vt);
        }
}

AudioProcessorEditor* PsyGlitchProcessor::createEditor() { return new PsyGlitchEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PsyGlitchProcessor(); }
