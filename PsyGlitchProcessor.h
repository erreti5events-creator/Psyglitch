#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <unordered_map>
#include <string>
#include "PsyGlitchDSP.h"
#include "PsyGlitchAutoParams.h"

// Modello della timeline (vive sul thread della GUI; l'audio legge solo le copie pubblicate)
struct TimelineModel
{
    struct Blk { double start = 0, len = 1; };
    struct Auto { int lane = 0, param = 0; std::vector<pg::APt> pts; };
    std::vector<Blk> blocks[pg::kNumFx];
    std::vector<Auto> autos;
    bool expanded[pg::kNumFx] {};
    double viewStart = 0.0, ppb = 36.0; // pixel per quarto
    int snap = 4;                       // indice nella tabella degli snap
    bool follow = true;
};

class PsyGlitchProcessor : public juce::AudioProcessor
{
public:
    PsyGlitchProcessor();
    ~PsyGlitchProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PsyGlitch"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- timeline (solo thread della GUI)
    TimelineModel& model() { return tl; }
    juce::CriticalSection& modelLock() { return tlLock; }
    void publish();                                   // invia il modello all'audio (senza lock nell'audio)
    void normaliseLane (int lane);                    // ordina e unisce i blocchi sovrapposti
    void randomizeRange (double startBeat, double lenBeats, bool addLayer);
    void clearRange (double startBeat, double lenBeats);

    juce::AudioProcessorValueTreeState apvts;
    pg::Engine engine;
    std::atomic<double> currentSampleRate { 44100.0 }, currentBpm { 145.0 };
    std::atomic<bool> hostPlaying { false };

private:
    float getP (const char* id) const;
    void readParams (pg::Params& p) const;

    pg::Params params;
    juce::Random random;
    std::vector<float> tmpR;

    TimelineModel tl;
    juce::CriticalSection tlLock;
    int tlVersion = 0;

    // triple buffer lock-free GUI -> audio
    std::unique_ptr<pg::Arrangement> arrBuf[3];
    std::atomic<int> arrMiddle { 1 };   // indice | 4 = nuovo dato
    int arrFront = 0, arrBack = 2;

    // accesso veloce ai parametri (niente allocazioni nell'audio)
    std::unordered_map<std::string, std::atomic<float>*> rawMap;
    std::unordered_map<std::string, juce::RangedAudioParameter*> paramMap;
    struct Override { const char* id = nullptr; float v = 0; };
    Override overrides[pg::kMaxAuto];
    int nOverrides = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyGlitchProcessor)
};
