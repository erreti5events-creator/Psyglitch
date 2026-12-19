#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PsyGlitchDSP.h"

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

    // pattern
    bool getStep (int pat, int step, int lane) const { return (engine.pattern[pat][step].load() >> lane) & 1u; }
    void setStep (int pat, int step, int lane, bool on)
    {
        auto& a = engine.pattern[pat][step];
        const uint32_t bit = 1u << lane;
        a.store (on ? (a.load() | bit) : (a.load() & ~bit));
    }
    uint32_t getMask (int pat, int step) const { return engine.pattern[pat][step].load(); }
    void setMask (int pat, int step, uint32_t m) { engine.pattern[pat][step].store (m); }
    void clearPattern (int pat);
    void randomizePattern (int pat, bool addLayer);
    void copyPattern (int from, int to);
    int  currentPattern() const;
    int  patternLength() const;

    juce::AudioProcessorValueTreeState apvts;
    pg::Engine engine;
    std::atomic<double> currentSampleRate { 44100.0 }, currentBpm { 145.0 };

private:
    void readParams();
    pg::Params params;
    juce::Random random;
    std::vector<float> tmpR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyGlitchProcessor)
};
