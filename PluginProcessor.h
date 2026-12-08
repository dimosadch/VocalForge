#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP.h"
#include "Params.h"

class VocalForgeProcessor : public juce::AudioProcessor
{
public:
    VocalForgeProcessor();
    ~VocalForgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VocalForge"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    // Пресеты живут внутри интерфейса плагина, поэтому для хоста программ всего одна
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Пресеты (вызываются из интерфейса)
    static juce::StringArray presetNames();
    void loadPreset (int index);
    int currentPreset = 0;

    juce::AudioProcessorValueTreeState apvts;

    // Измерители для интерфейса (дБ)
    std::atomic<float> meterIn { -100.0f }, meterOut { -100.0f };
    std::atomic<float> grLeveler { 0.0f }, grDeEss { 0.0f }, grPunch { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float param (const char* id) const noexcept;

    double sr = 44100.0;
    bool firstBlock = true;

    // 1 Clean
    vf::Biquad hp1, hp2, mud, harsh;
    // 2 Leveler, 4 Punch
    vf::Compressor comp1, comp2;
    // 3 De-ess
    vf::DeEsser deess;
    // 5 Saturation
    vf::Saturator sat;
    // 6 Tone
    vf::Biquad toneLow, toneMid, toneHigh;
    // 7-9 Doubler, Delay, Reverb
    vf::Doubler doubler;
    vf::Echo echo;
    vf::ReverbSend reverb;

    float limGain = 1.0f;

    vf::Smooth sInGain, sOutGain, sMaster;
    vf::Smooth mClean, mLeveler, mDeEss, mPunch, mSat, mTone, mDoubler, mEcho, mReverb;

    juce::AudioBuffer<float> dryBuf, sendBuf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalForgeProcessor)
};
