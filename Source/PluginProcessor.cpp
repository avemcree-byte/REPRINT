// SPDX-License-Identifier: GPL-3.0-only
#include "PluginProcessor.h"
#include "PluginEditor.h"
namespace {
// JUCE 7 Bool stores fractional host values; report its actual boolean state
// canonically so APVTS state restoration and host automation agree.
class CanonicalBool final:public juce::AudioParameterBool {
public:
    using juce::AudioParameterBool::AudioParameterBool;
    float getValue() const override {return get()?1.f:0.f;}
};
}
GenLossProcessor::GenLossProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
 state(*this,nullptr,"GENLOSS",layout()),oversampling(2,1,juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,true,true) {
    for(std::size_t i=0;i<pointers.size();++i)pointers[i]=state.getRawParameterValue(genloss::params[i].id);
    model=state.getRawParameterValue("model");speed=state.getRawParameterValue("speed");stepped=state.getRawParameterValue("stepped");
    wearPattern=state.getRawParameterValue("wearPattern");autoLevel=state.getRawParameterValue("autoLevel");tapeRun=state.getRawParameterValue("tapeRun");
    for(int i=0;i<12;++i)copyModel[std::size_t(i)]=state.getRawParameterValue("copyModel"+juce::String(i+1));
}
juce::AudioProcessorValueTreeState::ParameterLayout GenLossProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout result;
    int ordinal=0;
    for(const auto& p:genloss::params)result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{p.id,ordinal++<13?1:2},p.label,juce::NormalisableRange<float>{p.min,p.max,p.step},p.initial,juce::AudioParameterFloatAttributes{}.withLabel(p.unit)));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"model",1},"Machine Model",juce::StringArray{"Studio Master","Consumer Reel","Worn Archive","Dub Memory"},0));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"speed",1},"Tape Speed",juce::StringArray{"7.5 IPS","15 IPS","30 IPS"},1));
    result.add(std::make_unique<CanonicalBool>(juce::ParameterID{"stepped",1},"Stepped Generations",false));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"wearPattern",2},"Wear Pattern",juce::StringArray{"Oxide loss","Periodic dropout","Edge damage","Tape chew"},0));
    result.add(std::make_unique<CanonicalBool>(juce::ParameterID{"autoLevel",2},"Auto Level Match",false));
    result.add(std::make_unique<CanonicalBool>(juce::ParameterID{"tapeRun",2},"Tape Running",true));
    for(int i=1;i<=12;++i)result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"copyModel"+juce::String(i),2},"Copy "+juce::String(i)+" Machine",juce::StringArray{"Main model","Studio Master","Consumer Reel","Worn Archive","Dub Memory"},0));
    return result;
}
bool GenLossProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    return b.getMainInputChannelSet()==b.getMainOutputChannelSet()&&(b.getMainOutputChannelSet()==juce::AudioChannelSet::mono()||b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo());
}
void GenLossProcessor::prepareToPlay(double sr,int block) {
    maxBlock=juce::jmax(1,block);scratch.setSize(2,maxBlock);
    oversampling.initProcessing(std::size_t(maxBlock));oversampling.reset();
    engine.prepare(sr*2);inputGain.reset(sr,.04);inputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(value("input")));
    setLatencySamples(int(std::round(oversampling.getLatencyInSamples()))+int(std::ceil(engine.latency()/2.0)));
}
void GenLossProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) {
    juce::ScopedNoDenormals guard;
    genloss::Parameters p; p.generation=pointers[0]->load();p.drive=pointers[1]->load();p.bias=pointers[2]->load();p.age=pointers[3]->load();
    p.wow=pointers[4]->load();p.flutter=pointers[5]->load();p.wear=pointers[6]->load();p.noise=pointers[7]->load();p.bump=pointers[8]->load();
    p.width=pointers[9]->load();p.mix=pointers[10]->load();p.output=pointers[11]->load();p.model=int(model->load());p.speed=int(speed->load());p.stepped=stepped->load()>.5f;
    p.hum=pointers[13]->load();p.drift=pointers[14]->load();p.softness=pointers[15]->load();p.hfLoss=pointers[16]->load();
    p.transportRate=pointers[17]->load();p.brake=pointers[18]->load();p.startup=pointers[19]->load();p.humHz=pointers[20]->load();
    p.wearPattern=int(wearPattern->load());p.autoLevel=autoLevel->load()>.5f;p.tapeRun=tapeRun->load()>.5f;
    for(int i=0;i<12;++i)p.copyModels[std::size_t(i)]=int(copyModel[std::size_t(i)]->load())-1;
    engine.setParameters(p);inputGain.setTargetValue(juce::Decibels::decibelsToGain(pointers[12]->load()));
    bool playing=false;
    if(auto* ph=getPlayHead())if(auto pos=ph->getPosition())playing=pos->getIsPlaying();
    transport.store(playing);
    float inPeak=0,lPeak=0,rPeak=0;
    const int channels=b.getNumChannels();
    // Chunk hosts exceeding advertised block size: no allocation on audio thread.
    for(int offset=0;offset<b.getNumSamples();offset+=maxBlock) {
        const int n=juce::jmin(maxBlock,b.getNumSamples()-offset);
        for(int i=0;i<n;++i) {
            const float gain=inputGain.getNextValue();
            const float l=b.getSample(0,offset+i), r=channels>1?b.getSample(1,offset+i):l;
            inPeak=juce::jmax(inPeak,std::abs(l),std::abs(r));
            scratch.setSample(0,i,std::isfinite(l)?l*gain:0);scratch.setSample(1,i,std::isfinite(r)?r*gain:0);
        }
        juce::dsp::AudioBlock<float> block(scratch);auto shortBlock=block.getSubBlock(0,std::size_t(n));
        auto up=oversampling.processSamplesUp(shortBlock);
        for(std::size_t i=0;i<up.getNumSamples();++i) {
            const auto y=engine.process(up.getSample(0,int(i)),up.getSample(1,int(i)));up.setSample(0,int(i),y[0]);up.setSample(1,int(i),y[1]);
        }
        oversampling.processSamplesDown(shortBlock);
        for(int i=0;i<n;++i) {
            const float l=scratch.getSample(0,i),r=scratch.getSample(1,i);
            b.setSample(0,offset+i,channels==1?(l+r)*.5f:l);if(channels>1)b.setSample(1,offset+i,r);
            lPeak=juce::jmax(lPeak,std::abs(l));rPeak=juce::jmax(rPeak,std::abs(r));
        }
    }
    inputMeter.store(inPeak);leftMeter.store(lPeak);rightMeter.store(rPeak);
    tapeVelocity.store(float(engine.tapeVelocity()));matchDb.store(juce::Decibels::gainToDecibels(float(engine.levelMatchGain())));
}
void GenLossProcessor::setCurrentProgram(int index) {
    index=juce::jlimit(0,getNumPrograms()-1,index);const auto& p=genloss::presets[std::size_t(index)];
    auto set=[this](const char* id,float v){auto* param=state.getParameter(id);param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(v));param->endChangeGesture();};
    set("model",float(p.model));set("speed",float(p.speed));set("generation",p.generation);set("drive",p.drive);set("age",p.age);set("wow",p.wow);set("flutter",p.flutter);set("wear",p.wear);set("noise",p.noise);set("bump",p.bump);set("width",p.width);set("mix",p.mix);
    for(std::size_t i=13;i<genloss::params.size();++i)set(genloss::params[i].id,genloss::params[i].initial);
    for(int i=1;i<=12;++i)set(("copyModel"+juce::String(i)).toRawUTF8(),0);
    set("wearPattern",index==12?3.f:0.f);set("autoLevel",0);set("tapeRun",1);
    set("bias",.5f);set("input",0);set("output",0);set("stepped",0);program.store(index);
}
void GenLossProcessor::getStateInformation(juce::MemoryBlock& data) {
    auto tree=state.copyState();tree.setProperty("schema",2,nullptr);tree.setProperty("program",program.load(),nullptr);tree.setProperty("reducedMotion",reducedMotion.load(),nullptr);tree.setProperty("compactView",compactView.load(),nullptr);
    if(auto xml=tree.createXml())copyXmlToBinary(*xml,data);
}
void GenLossProcessor::setStateInformation(const void* data,int size) {
    if(auto xml=getXmlFromBinary(data,size))if(xml->hasTagName("GENLOSS")) {
        auto tree=juce::ValueTree::fromXml(*xml);program.store(juce::jlimit(0,getNumPrograms()-1,int(tree.getProperty("program",0))));reducedMotion.store(bool(tree.getProperty("reducedMotion",false)));compactView.store(bool(tree.getProperty("compactView",false)));
        // Old sessions have no v0.2 parameters: fill absent IDs with their defaults,
        // rather than keeping values from a previously loaded new session.
        auto merged=state.copyState();
        for(const auto& spec:genloss::params){auto* par=state.getParameter(spec.id);merged.getChildWithProperty("id",spec.id).setProperty("value",spec.initial,nullptr);(void)par;}
        for(int i=0;i<merged.getNumChildren();++i){auto child=merged.getChild(i);auto old=tree.getChildWithProperty("id",child.getProperty("id"));
            if(old.isValid())child.setProperty("value",old.getProperty("value"),nullptr);
            else {const auto id=child.getProperty("id").toString();if(id=="tapeRun")child.setProperty("value",1.f,nullptr);else if(id=="autoLevel"||id=="wearPattern"||id.startsWith("copyModel"))child.setProperty("value",0.f,nullptr);}}
        state.replaceState(merged);
    }
}
juce::AudioProcessorEditor* GenLossProcessor::createEditor(){return new GenLossEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new GenLossProcessor();}

juce::MemoryBlock GenLossProcessor::snapshot(){juce::MemoryBlock data;getStateInformation(data);return data;}
juce::Result GenLossProcessor::renderFile(const juce::File& source,const juce::File& dest,const juce::MemoryBlock& settings,std::atomic<bool>& cancel){
    if(source==dest||dest.exists())return juce::Result::fail("Choose a new WAV filename; existing files are never overwritten.");
    juce::AudioFormatManager formats;formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(source));
    if(!reader||reader->numChannels<1||reader->numChannels>2||reader->lengthInSamples<=0)return juce::Result::fail("Choose a mono/stereo WAV or AIFF recording.");
    GenLossProcessor render;render.setStateInformation(settings.getData(),int(settings.getSize()));
    auto buses=render.getBusesLayout();auto channels=juce::AudioChannelSet::canonicalChannelSet(int(reader->numChannels));
    buses.inputBuses.set(0,channels);buses.outputBuses.set(0,channels);render.setBusesLayout(buses);render.prepareToPlay(reader->sampleRate,1024);
    // Prime the target controls, then reset DSP histories at those controls.
    juce::AudioBuffer<float> prime(int(reader->numChannels),1);prime.clear();juce::MidiBuffer primeMidi;
    render.processBlock(prime,primeMidi);render.prepareToPlay(reader->sampleRate,1024);
    juce::TemporaryFile temp(dest);auto stream=temp.getFile().createOutputStream();if(!stream)return juce::Result::fail("Cannot create output file.");
    juce::WavAudioFormat wav;std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.release(),reader->sampleRate,reader->numChannels,24,{},0));
    if(!writer)return juce::Result::fail("Cannot create WAV writer.");
    const auto length=reader->lengthInSamples;const int latency=render.getLatencySamples();
    juce::AudioBuffer<float> audio(int(reader->numChannels),1024);juce::MidiBuffer midi;
    for(juce::int64 pos=0;pos<length+latency;pos+=1024){
        if(cancel.load())return juce::Result::fail("Render cancelled; original audio is unchanged.");
        const int n=int(std::min<juce::int64>(1024,length+latency-pos));audio.setSize(int(reader->numChannels),n,false,false,true);audio.clear();
        const int valid=int(std::max<juce::int64>(0,std::min<juce::int64>(n,length-pos)));
        if(valid>0&&!reader->read(&audio,0,valid,pos,true,true))return juce::Result::fail("Could not read input audio.");
        render.processBlock(audio,midi);const int start=int(std::max<juce::int64>(0,latency-pos));
        if(start<n&&!writer->writeFromAudioSampleBuffer(audio,start,n-start))return juce::Result::fail("Could not write output audio.");
    }
    writer.reset();if(cancel.load())return juce::Result::fail("Render cancelled.");
    if(dest.exists())return juce::Result::fail("The destination was created while rendering. Choose a new filename.");
    if(!temp.overwriteTargetFileWithTemporary())return juce::Result::fail("Could not save rendered file.");
    return juce::Result::ok();
}
