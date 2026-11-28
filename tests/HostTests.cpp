// SPDX-License-Identifier: GPL-3.0-only
#include "PluginProcessor.h"
#include <iostream>
#include <stdexcept>
void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    try {
        GenLossProcessor p;p.prepareToPlay(48000,64);require(p.getLatencySamples()>480,"Oversampling latency must be reported");
        auto* generation=p.state.getParameter("generation");generation->setValueNotifyingHost(generation->convertTo0to1(7.25f));
        juce::MemoryBlock state;p.getStateInformation(state);GenLossProcessor restored;restored.setStateInformation(state.getData(),int(state.getSize()));require(std::abs(restored.value("generation")-7.25f)<.01f,"State roundtrip");
        restored.setStateInformation("invalid",7);require(std::abs(restored.value("generation")-7.25f)<.01f,"Invalid state altered controls");
        auto* step=p.state.getParameter("stepped");step->setValueNotifyingHost(.395163f);p.getStateInformation(state);
        step->setValueNotifyingHost(.8f);p.setStateInformation(state.getData(),int(state.getSize()));
        require(step->getValue()==0.f,"Fractional bool host automation must restore canonical state");
        juce::MidiBuffer midi;juce::AudioBuffer<float> audio(2,257); // Exceeds advertised block size.
        for(int preset=0;preset<p.getNumPrograms();++preset) {
            p.setCurrentProgram(preset);require(p.getCurrentProgram()==preset,"Preset program selection");
            for(int block=0;block<20;++block){for(int ch=0;ch<2;++ch)for(int i=0;i<257;++i)audio.setSample(ch,i,float(.2*std::sin((i+block*257)*.1)));p.processBlock(audio,midi);for(int ch=0;ch<2;++ch)for(int i=0;i<257;++i)require(std::isfinite(audio.getSample(ch,i)),"Preset output finite");}
        }
        auto layout=p.getBusesLayout();layout.inputBuses.set(0,juce::AudioChannelSet::mono());layout.outputBuses.set(0,juce::AudioChannelSet::mono());require(p.setBusesLayout(layout),"Mono bus layout");p.prepareToPlay(44100,512);
        audio.setSize(1,512);audio.clear();p.processBlock(audio,midi);
        require(p.state.getParameter("model")&&p.state.getParameter("stepped"),"Host automation parameters");
        std::cout<<"PASS host state, malformed state, all presets, oversized blocks, mono/stereo, latency, automation IDs\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
