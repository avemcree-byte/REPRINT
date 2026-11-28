// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "PluginProcessor.h"
#include <thread>
class BrassLook final:public juce::LookAndFeel_V4 {
public:
    BrassLook();
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
};
class GenLossEditor final:public juce::AudioProcessorEditor,private juce::Timer {
public:
    explicit GenLossEditor(GenLossProcessor&);
    ~GenLossEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    GenLossProcessor& processor;
    juce::Component content;
    juce::ComboBox wearPattern;
    std::array<juce::ComboBox,12> copyModels;
    std::array<juce::Label,12> copyLabels;
    std::array<juce::TextButton,13> history;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> copyAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> wearAttach;
    juce::ToggleButton autoLevel{"AUTO LEVEL"},tapeRun{"RUN TAPE"},compact{"COMPACT"};
    juce::TextButton render{"REPRINT TO WAV"},cancelRender{"CANCEL"};
    juce::Label renderStatus;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoAttach,runAttach;
    std::unique_ptr<juce::FileChooser> chooser;
    std::thread renderThread;
    std::atomic<bool> cancel{false},rendering{false};
    void beginRender();
    void updateView();
    int logicalHeight() const {return processor.compactView.load()?938:1260;}
    BrassLook look;
    std::array<juce::Slider,genloss::params.size()> sliders;
    std::array<juce::Label,genloss::params.size()> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::ComboBox model,speed,preset;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttach,speedAttach;
    juce::ToggleButton step{"STEP"},motion{"STILL"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> stepAttach;
    juce::TooltipWindow tooltip{this,600};
    double angle=0, tapePhase=0, running=0, lastTime=0;
    float vuL=0,vuR=0;int activityHold=0;
    void timerCallback() override;
    void drawReel(juce::Graphics&,float,float,float,int,double);
    void drawMeter(juce::Graphics&,float,float,float,const char*);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GenLossEditor)
};
