// SPDX-License-Identifier: GPL-3.0-only
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
#include <stdexcept>
void ensure(bool b,const char* why){if(!b)throw std::runtime_error(why);}
void set(GenLossProcessor& p,const char* id,float v){auto* a=p.state.getParameter(id);ensure(a!=nullptr,"Missing parameter");a->setValueNotifyingHost(a->convertTo0to1(v));}
int main(){juce::ScopedJuceInitialiser_GUI gui;try{
 GenLossProcessor p;set(p,"copyModel7",4);set(p,"hfLoss",.6f);set(p,"wearPattern",3);set(p,"autoLevel",1);set(p,"tapeRun",0);
 p.compactView.store(true);auto data=p.snapshot();GenLossProcessor recall;recall.setStateInformation(data.getData(),int(data.getSize()));
 ensure(recall.value("copyModel7")==4&&recall.value("wearPattern")==3&&recall.value("autoLevel")==1&&recall.value("tapeRun")==0&&recall.compactView.load(),"New state did not recall");
 auto old=p.state.copyState();
 for(int i=old.getNumChildren();--i>=0;){const auto id=old.getChild(i).getProperty("id").toString();bool keep=id=="model"||id=="speed"||id=="stepped";for(int j=0;j<13;++j)keep=keep||id==genloss::params[std::size_t(j)].id;if(!keep)old.removeChild(i,nullptr);}
 old.setProperty("schema",1,nullptr);juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*old.createXml(),legacy);recall.setStateInformation(legacy.getData(),int(legacy.getSize()));
 ensure(recall.value("hfLoss")==0&&recall.value("copyModel7")==0&&recall.value("tapeRun")==1,"Old sessions retained unrelated new-control values");
 for(int generation=0;generation<=12;++generation){set(p,"generation",float(generation));ensure(p.value("generation")==float(generation),"History generation recall failed");}
 for(int i=0;i<p.getNumPrograms();++i){p.setCurrentProgram(i);ensure(p.value("copyModel7")==0&&p.value("tapeRun")==1,"Preset did not reset chain/transport");}
 p.prepareToPlay(48000,128);std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());ensure(editor->isResizable(),"Editor not resizable");
 ensure(editor->getHeight()<editor->getWidth(),"Compact view did not remove deck height");editor.reset();
 const auto dir=juce::File::getCurrentWorkingDirectory().getChildFile("render-test-"+juce::Uuid().toString());ensure(dir.createDirectory().wasOk(),"Cannot create test directory");
 const auto source=dir.getChildFile("source.wav"),target=dir.getChildFile("print.wav"),cancelled=dir.getChildFile("cancelled.wav");
 juce::WavAudioFormat wav;auto stream=source.createOutputStream();std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.release(),48000,1,24,{},0));ensure(writer!=nullptr,"Input writer missing");
 juce::AudioBuffer<float> input(1,48000);for(int n=0;n<48000;++n)input.setSample(0,n,float(.1*std::sin(2*juce::MathConstants<double>::pi*440*n/48000)));ensure(writer->writeFromAudioSampleBuffer(input,0,48000),"Input write failed");writer.reset();
 const auto sourceBytes=source.getSize();juce::MemoryBlock original;source.loadFileAsData(original);set(p,"generation",0);set(p,"input",-6);set(p,"output",0);set(p,"width",1);set(p,"mix",1);set(p,"transportRate",1);set(p,"tapeRun",1);
 std::atomic<bool> cancel{false};ensure(GenLossProcessor::renderFile(source,target,p.snapshot(),cancel).wasOk(),"Render failed");
 juce::AudioFormatManager manager;manager.registerBasicFormats();std::unique_ptr<juce::AudioFormatReader> reader(manager.createReaderFor(target));ensure(reader&&reader->lengthInSamples==48000&&reader->numChannels==1&&reader->sampleRate==48000,"Rendered length/channels/rate changed");
 juce::AudioBuffer<float> printed(1,48000);reader->read(&printed,0,48000,0,true,true);const float rms=printed.getRMSLevel(0,1000,46000);ensure(rms>.032f&&rms<.039f,"Offline render ignored input level or latency alignment");
 juce::MemoryBlock after;source.loadFileAsData(after);ensure(source.getSize()==sourceBytes&&original==after,"Original recording changed");ensure(GenLossProcessor::renderFile(source,target,p.snapshot(),cancel).failed(),"Existing output overwritten");
 cancel.store(true);ensure(GenLossProcessor::renderFile(source,cancelled,p.snapshot(),cancel).failed()&&!cancelled.exists(),"Cancellation left an output file");
 std::cout<<"PASS new/legacy state, 13 history positions, 15 presets, compact resizing, offline WAV content/latency/format, source preservation, overwrite protection and cancellation\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
