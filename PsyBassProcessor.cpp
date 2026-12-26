#include "PsyBassProcessor.h"
#include "PsyBassEditor.h"
#include "PsyBassModels.h"

using namespace juce;

namespace
{
using Layout = AudioProcessorValueTreeState::ParameterLayout;
using StrFn  = std::function<String (float, int)>;

String fmtPct (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; }
String fmtDb (float v, int)  { return String (v, 1) + " dB"; }
String fmtSt (float v, int)  { const float r = std::round (v * 10.0f) / 10.0f; return (r > 0 ? "+" : "") + String (r, 1) + " st"; }
String fmtCt (float v, int)  { const int c = roundToInt (v); return (c > 0 ? "+" : "") + String (c) + " ct"; }
String fmtHz (float v, int)  { return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz"; }
String fmtMs (float v, int)  { return v < 10.0f ? String (v, 1) + " ms" : (v < 1000.0f ? String (roundToInt (v)) + " ms" : String (v / 1000.0f, 2) + " s"); }
String fmtOct (float v, int) { return String (v * 6.0f, 1) + " oct"; }

void addF (Layout& l, const char* id, const char* name, float lo, float hi, float def, StrFn fn, float centre = 0.0f)
{
    NormalisableRange<float> r (lo, hi);
    if (centre > lo && centre < hi) r.setSkewForCentre (centre);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withStringFromValueFunction (fn)));
}
void addI (Layout& l, const char* id, const char* name, int lo, int hi, int def)
{
    l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v); })));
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

AudioProcessorValueTreeState::ParameterLayout PsyBassProcessor::createLayout()
{
    Layout l;
    const StringArray waves { "Sine", "Triangle", "Saw", "Square", "Pulse" };
    // uscita
    addF (l, "volume",  "Volume", -36.0f, 6.0f, -4.0f, fmtDb);
    addF (l, "glide",   "Glide", 0.0f, 300.0f, 0.0f, fmtMs, 60.0f);
    addB (l, "legato",  "Legato", false);
    addF (l, "velSens", "Velocity", 0.0f, 1.0f, 0.2f, fmtPct);
    addF (l, "drive",   "Drive", 0.0f, 1.0f, 0.15f, fmtPct);
    // corda (VB-1)
    addF (l, "vbLevel",  "String Volume", 0.0f, 1.0f, 0.85f, fmtPct);
    addI (l, "vbOct",    "String Octave", -1, 1, 0);
    addF (l, "vbWave",   "String Waveform", 0.0f, 1.0f, 0.5f, fmtPct);
    addF (l, "vbPick",   "Pick Position", 0.0f, 1.0f, 0.25f, fmtPct);
    addF (l, "vbPickup", "Pickup Position", 0.0f, 1.0f, 0.3f, fmtPct);
    addF (l, "vbDamper", "Damper", 0.0f, 1.0f, 0.5f, fmtPct);
    // oscillatori in somma
    for (auto o : { "1", "2" })
    {
        const String P = String ("o") + o, N = String ("Osc ") + o + " ";
        addC (l, (P + "Wave").toRawUTF8(), (N + "Wave").toRawUTF8(), waves, o[0] == '1' ? 2 : 3);
        addI (l, (P + "Oct").toRawUTF8(), (N + "Octave").toRawUTF8(), -2, 2, 0);
        addI (l, (P + "Semi").toRawUTF8(), (N + "Semi").toRawUTF8(), -12, 12, 0);
        addF (l, (P + "Fine").toRawUTF8(), (N + "Fine").toRawUTF8(), -50.0f, 50.0f, 0.0f, fmtCt);
        addF (l, (P + "Level").toRawUTF8(), (N + "Level").toRawUTF8(), 0.0f, 1.0f, 0.0f, fmtPct);
    }
    // sub
    addC (l, "subWave",  "Sub Wave", { "Sine", "Triangle", "Square" }, 0);
    addC (l, "subOct",   "Sub Octave", { "+1", "0", "-1", "-2" }, 1);
    addF (l, "subLevel", "Sub Level", 0.0f, 1.0f, 0.3f, fmtPct);
    addB (l, "subThru",  "Sub Thru Filter", false);
    // filtro sul registro del basso
    addF (l, "cutoff", "Cutoff", 30.0f, 8000.0f, 6000.0f, fmtHz, 400.0f);
    addF (l, "reso",   "Resonance", 0.0f, 1.0f, 0.05f, fmtPct);
    addF (l, "fEnv",   "Filter Env", 0.0f, 1.0f, 0.0f, fmtOct);
    addF (l, "fKey",   "Key Track", 0.0f, 1.0f, 0.3f, fmtPct);
    addF (l, "fDrive", "Filter Drive", 0.0f, 1.0f, 0.1f, fmtPct);
    // inviluppi con tempi da basso
    addF (l, "fA", "Flt Attack", 0.0f, 20.0f, 0.5f, fmtMs, 3.0f);
    addF (l, "fD", "Flt Decay", 5.0f, 800.0f, 120.0f, fmtMs, 120.0f);
    addF (l, "fS", "Flt Sustain", 0.0f, 1.0f, 0.0f, fmtPct);
    addF (l, "fR", "Flt Release", 2.0f, 400.0f, 40.0f, fmtMs, 40.0f);
    addF (l, "aA", "Amp Attack", 0.0f, 20.0f, 0.3f, fmtMs, 3.0f);
    addF (l, "aD", "Amp Decay", 5.0f, 1500.0f, 600.0f, fmtMs, 200.0f);
    addF (l, "aS", "Amp Sustain", 0.0f, 1.0f, 1.0f, fmtPct);
    addF (l, "aR", "Amp Release", 2.0f, 400.0f, 30.0f, fmtMs, 40.0f);
    // punch
    addF (l, "pitchAmt",  "Punch Pitch", 0.0f, 24.0f, 0.0f, fmtSt, 6.0f);
    addF (l, "pitchTime", "Punch Time", 1.0f, 80.0f, 12.0f, fmtMs, 15.0f);
    addF (l, "click",     "Click", 0.0f, 1.0f, 0.0f, fmtPct);
    return l;
}

PsyBassProcessor::PsyBassProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

bool PsyBassProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono();
}

void PsyBassProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate);
    mono.assign ((size_t) jmax (samplesPerBlock, 4096), 0.0f);
}

void PsyBassProcessor::readParams()
{
    auto v  = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto iv = [&] (const char* id) { return (int) std::lround (v (id)); };
    auto& p = params;
    p.volumeDb = v ("volume"); p.glideMs = v ("glide"); p.legato = v ("legato") > 0.5f; p.velSens = v ("velSens"); p.drive = v ("drive");
    p.vbLevel = v ("vbLevel"); p.vbOct = iv ("vbOct"); p.vbWave = v ("vbWave"); p.vbPick = v ("vbPick"); p.vbPickup = v ("vbPickup"); p.vbDamper = v ("vbDamper");
    p.o1Wave = iv ("o1Wave"); p.o1Oct = iv ("o1Oct"); p.o1Semi = iv ("o1Semi"); p.o1Fine = v ("o1Fine"); p.o1Level = v ("o1Level");
    p.o2Wave = iv ("o2Wave"); p.o2Oct = iv ("o2Oct"); p.o2Semi = iv ("o2Semi"); p.o2Fine = v ("o2Fine"); p.o2Level = v ("o2Level");
    p.subWave = iv ("subWave"); p.subOct = iv ("subOct"); p.subLevel = v ("subLevel"); p.subThru = v ("subThru") > 0.5f;
    p.cutoff = v ("cutoff"); p.reso = v ("reso"); p.fEnv = v ("fEnv"); p.fKey = v ("fKey"); p.fDrive = v ("fDrive");
    p.fA = v ("fA"); p.fD = v ("fD"); p.fS = v ("fS"); p.fR = v ("fR");
    p.aA = v ("aA"); p.aD = v ("aD"); p.aS = v ("aS"); p.aR = v ("aR");
    p.pitchAmt = v ("pitchAmt"); p.pitchTime = v ("pitchTime"); p.click = v ("click");
}

void PsyBassProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n <= 0) return;
    readParams();
    engine.setParams (params);
    if ((int) mono.size() < n) mono.resize ((size_t) n);

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = jlimit (0, n, meta.samplePosition);
        if (t > pos) { engine.render (mono.data() + pos, t - pos); pos = t; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
        else if (m.isPitchWheel()) engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f);
    }
    if (pos < n) engine.render (mono.data() + pos, n - pos);

    for (int c = 0; c < buffer.getNumChannels(); ++c)
        buffer.copyFrom (c, 0, mono.data(), n);

    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i) { scopeBuffer[w] = mono[(size_t) i]; w = (w + 1) & (kScopeSize - 1); }
    scopeWrite.store (w, std::memory_order_release);
    scopeFreq.store (engine.displayFreq.load());
}

void PsyBassProcessor::loadModel (int index)
{
    const auto& models = pb::getModels();
    if (index < 0 || index >= (int) models.size()) return;
    currentModel = index;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (prm))
        { rp->beginChangeGesture(); rp->setValueNotifyingHost (rp->getDefaultValue()); rp->endChangeGesture(); }
    for (const auto& [id, val] : models[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
        { rp->beginChangeGesture(); rp->setValueNotifyingHost (rp->convertTo0to1 (val)); rp->endChangeGesture(); }
}

void PsyBassProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("model", currentModel.load(), nullptr);
    state.setProperty ("ver", 2, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void PsyBassProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = ValueTree::fromXml (*xml);
            currentModel = (int) vt.getProperty ("model", 0);
            apvts.replaceState (vt);
        }
}

AudioProcessorEditor* PsyBassProcessor::createEditor() { return new PsyBassEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PsyBassProcessor(); }
