// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <JuceHeader.h>
#include "dsp/TapeEngine.h"
#include "ParameterMap.h"
class GenLossProcessor final : public juce::AudioProcessor {
public:
    GenLossProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override {return true;}
    const juce::String getName() const override {return "REPRINT";}
    bool acceptsMidi() const override {return false;}
    bool producesMidi() const override {return false;}
    double getTailLengthSeconds() const override {return .05;}
    int getNumPrograms() override {return int(genloss::presets.size());}
    int getCurrentProgram() override {return program.load();}
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override {return genloss::presets[std::size_t(juce::jlimit(0,getNumPrograms()-1,i))].name;}
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> inputMeter{0}, leftMeter{0}, rightMeter{0};
    std::atomic<bool> transport{false};
    std::atomic<bool> reducedMotion{false};
    std::atomic<bool> compactView{false};
    std::atomic<float> tapeVelocity{1}, matchDb{0};
    juce::MemoryBlock snapshot();
    static juce::Result renderFile(const juce::File&,const juce::File&,const juce::MemoryBlock&,std::atomic<bool>&);
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    float value(const char* id) const {return state.getRawParameterValue(id)->load();}
private:
    genloss::TapeEngine engine;
    juce::dsp::Oversampling<float> oversampling;
    juce::AudioBuffer<float> scratch;
    std::array<std::atomic<float>*,genloss::params.size()> pointers{};
    std::atomic<float> *model=nullptr,*speed=nullptr,*stepped=nullptr;
    std::array<std::atomic<float>*,12> copyModel{};
    std::atomic<float> *wearPattern=nullptr,*autoLevel=nullptr,*tapeRun=nullptr;
    juce::SmoothedValue<float> inputGain;
    int maxBlock=0; std::atomic<int> program{0};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GenLossProcessor)
};
