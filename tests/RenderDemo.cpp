// SPDX-License-Identifier: GPL-3.0-only
// Synthetic original audio to compare generations through the actual plugin.
#include "PluginProcessor.h"
#include <iostream>
int main(int argc,char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File folder(argc>1?argv[1]:".");folder.createDirectory();
    constexpr int rate=48000,seconds=8,block=512;
    for(int generation:{0,1,3,7,12}) {
        GenLossProcessor p;p.prepareToPlay(rate,block);
        auto set=[&p](const char* id,float value){auto* par=p.state.getParameter(id);par->setValueNotifyingHost(par->convertTo0to1(value));};
        set("generation",float(generation));set("model",1);set("age",.5f);set("wow",.25f);set("flutter",.15f);set("noise",.25f);set("wear",.3f);
        juce::AudioBuffer<float> buffer(2,block);juce::MidiBuffer midi;
        // Warm parameter ramps and magnetic histories before the excerpt.
        for(int i=0;i<100;++i){buffer.clear();p.processBlock(buffer,midi);}
        auto file=folder.getChildFile("Generation-"+juce::String(generation)+".wav");
        auto stream=file.createOutputStream();if(!stream)return 1;stream->setPosition(0);stream->truncate();
        juce::WavAudioFormat wav;
        auto writer=std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(stream.release(),rate,2,24,{},0));if(!writer)return 1;
        uint32_t rng=77;
        for(int offset=0;offset<rate*seconds;offset+=block) {
            const int count=juce::jmin(block,rate*seconds-offset);
            for(int i=0;i<block;++i) {
                const double t=double(offset+i)/rate,beat=std::fmod(t,.5),sixteenth=std::fmod(t,.125);
                rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;const double noise=double(rng)/4294967295.0*2-1;
                const double kick=.32*std::sin(2*genloss::pi*(55*beat+2*(1-std::exp(-beat*35))))*std::exp(-beat*18);
                const double hat=.045*noise*std::exp(-sixteenth*95);
                const std::array<double,4> notes{{130.8128,155.5635,174.6141,116.5409}};
                const double f=notes[std::size_t(int(t/2)%4)],env=.1*(.65+.35*std::cos(2*genloss::pi*.5*t));
                const double chord=env*(std::sin(2*genloss::pi*f*t)+.35*std::sin(2*genloss::pi*f*1.5*t)+.2*std::sin(2*genloss::pi*f*2*t));
                const double fade=std::clamp(t/.02,0.0,1.0)*std::clamp((seconds-t)/.15,0.0,1.0);
                buffer.setSample(0,i,float(fade*(kick+hat+chord)));buffer.setSample(1,i,float(fade*(kick+hat*.85+chord*.96)));
            }
            p.processBlock(buffer,midi);writer->writeFromAudioSampleBuffer(buffer,0,count);
        }
        std::cout<<file.getFileName()<<'\n';
    }
}
