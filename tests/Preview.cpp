// SPDX-License-Identifier: GPL-3.0-only
#include "PluginProcessor.h"
#include "PluginEditor.h"
class PreviewApp:public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override {return "REPRINT Preview";}
    const juce::String getApplicationVersion() override {return "0.2.0";}
    void initialise(const juce::String& args) override {
        GenLossProcessor p;p.prepareToPlay(48000,512);
        auto* gen=p.state.getParameter("generation");gen->setValueNotifyingHost(gen->convertTo0to1(3));
        auto parts=juce::StringArray::fromTokens(args,true);
        if(parts.size()>1){auto* model=p.state.getParameter("model");model->setValueNotifyingHost(model->convertTo0to1(parts[1].getFloatValue()));}
        if(parts.size()>2)p.compactView.store(parts[2].getIntValue()!=0);
        GenLossEditor editor(p);
        auto image=editor.createComponentSnapshot(editor.getLocalBounds(),true,1);
        juce::File destination(parts.size()?parts[0].unquoted():"preview.png");
        if(auto out=destination.createOutputStream()){out->setPosition(0);out->truncate();juce::PNGImageFormat png;png.writeImageToStream(image,*out);}
        quit();
    }
    void shutdown() override {}
};
START_JUCE_APPLICATION(PreviewApp)
