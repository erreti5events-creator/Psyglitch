#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PsyBassDSP.h"

class PsyBassProcessor : public juce::AudioProcessor
{
public:
    PsyBassProcessor();
    ~PsyBassProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PsyBass"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void loadModel (int index);
    int getCurrentModel() const { return currentModel.load(); }

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int kScopeSize = 16384;
    float scopeBuffer[kScopeSize] {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> scopeFreq { 0.0f };
    std::atomic<double> currentSampleRate { 44100.0 };

private:
    void readParams();
    pb::Engine engine;
    pb::Params params;
    std::atomic<int> currentModel { 0 };
    std::vector<float> mono;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyBassProcessor)
};
