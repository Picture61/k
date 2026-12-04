#pragma once
#include "Common.h"
#include "Synth.h"
#include "Presets.h"

struct DelayLine
{
    std::vector<float> buf;
    int w = 0;
    void init (int n) { buf.assign ((size_t) juce::jmax (8, n), 0.f); w = 0; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.f); }
    int size() const { return (int) buf.size(); }
    void write (float x) { buf[(size_t) w] = x; if (++w >= size()) w = 0; }
    float read (float d) const
    {
        float rp = (float) w - d;
        while (rp < 0.f) rp += (float) size();
        const int i0 = (int) rp;
        const float f = rp - (float) i0;
        const int i1 = (i0 + 1) % size();
        return buf[(size_t) i0] * (1.f - f) + buf[(size_t) i1] * f;
    }
};

class MBsonicProcessor : public juce::AudioProcessor
{
public:
    MBsonicProcessor();
    ~MBsonicProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    { return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MBsonic"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return (int) bank.size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- arayuz icin
    juce::AudioProcessorValueTreeState apvts;
    std::vector<Preset> bank;
    int currentProgram = 0;

    void changeProgramBy (int delta);
    void selectProgramFromUI (int index);
    bool savePresetFile (const juce::File& f);
    bool loadPresetFile (const juce::File& f);
    bool saveBankFile (const juce::File& f);
    bool loadBankFile (const juce::File& f);

    void copyScope (float* dest, int num) const;
    std::atomic<double> dispBpm { 128.0 }, dispPpq { 0.0 };
    std::atomic<int> dispNum { 4 }, dispDen { 4 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float P (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    SynthParams makeParams() const;
    std::map<juce::String, float> currentValues() const;
    void applyPreset (int index);
    void updateTransport (int numSamples);
    void runArp (juce::MidiBuffer& in, juce::MidiBuffer& out, int n, bool stepMode);
    void processEffects (float* L, float* R, int n);

    mb::Synth synth;
    std::map<juce::String, float> defaults;

    double sr = 44100.0, curBpm = 128.0, internalPpq = 0.0;

    // arp
    std::vector<int> arpHeld;
    int arpCounter = 0, arpStep = 0, arpSounding = -1;
    bool lastArp = false;

    // efektler
    DelayLine dlL, dlR, preL, preR;
    float delSm = 0.f, fbL = 0.f, fbR = 0.f;
    bool delWasOn = false;
    juce::Reverb reverb;
    juce::AudioBuffer<float> revBuf;

    // spektrum
    static constexpr int kScopeSize = 16384;
    std::array<float, kScopeSize> scopeBuf {};
    std::atomic<int> scopeW { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MBsonicProcessor)
};
