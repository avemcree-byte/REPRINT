// SPDX-License-Identifier: GPL-3.0-only
#include "PluginEditor.h"
namespace {
auto cream=juce::Colour(0xffd5c7a4),gold=juce::Colour(0xffc59b54),charcoal=juce::Colour(0xff191b1b);
void caption(juce::Graphics& g,const juce::String& s,juce::Rectangle<int> r,float size=12,juce::Justification align=juce::Justification::centred) {
    g.setColour(cream);g.setFont(juce::Font(size,juce::Font::plain));g.drawText(s,r,align);
}
void screw(juce::Graphics& g,float x,float y) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffc2bba6),x-3,y-3,juce::Colour(0xff4d5149),x+4,y+4,false));g.fillEllipse(x-5,y-5,10,10);
    g.setColour(juce::Colour(0xff20221e));g.drawLine(x-3,y,x+3,y,1.5f);
}
}
BrassLook::BrassLook() {
    setColour(juce::Slider::textBoxTextColourId,cream);setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff111513));
    setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
    setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff111513));setColour(juce::ComboBox::textColourId,cream);
    setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff5c5844));setColour(juce::ComboBox::arrowColourId,gold);
    setColour(juce::PopupMenu::backgroundColourId,charcoal);setColour(juce::PopupMenu::textColourId,cream);
    setColour(juce::ToggleButton::textColourId,cream);setColour(juce::ToggleButton::tickColourId,gold);
}
void BrassLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider& slider) {
    const float r=juce::jmin(float(w),float(h))*.38f,cx=x+w*.5f,cy=y+h*.5f;
    g.setColour(juce::Colour(0xff060909));g.fillEllipse(cx-r-3,cy-r+3,2*r+6,2*r+6);
    for(int i=0;i<=12;++i) {
        const float a=start+(end-start)*float(i)/12;
        g.setColour(i<=int(pos*12)?gold:juce::Colour(0xff555548));
        g.drawLine(cx+std::sin(a)*(r+7),cy-std::cos(a)*(r+7),cx+std::sin(a)*(r+11),cy-std::cos(a)*(r+11),1.3f);
    }
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff8e3a8),cx-r*.5f,cy-r,juce::Colour(0xff6e4827),cx+r,cy+r,false));
    g.fillEllipse(cx-r,cy-r,2*r,2*r);
    for(int i=0;i<64;++i) {
        const float a=float(i)*juce::MathConstants<float>::twoPi/64;
        g.setColour(i%2?juce::Colour(0xff5c4125):juce::Colour(0xffe1bb75));
        g.drawLine(cx+std::sin(a)*(r-4),cy+std::cos(a)*(r-4),cx+std::sin(a)*r,cy+std::cos(a)*r,.8f);
    }
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe1c48b),cx-r*.6f,cy-r*.7f,juce::Colour(0xff97713d),cx+r*.5f,cy+r*.7f,false));
    g.fillEllipse(cx-r+5,cy-r+5,2*r-10,2*r-10);
    for(int i=8;i<int(r);i+=3) {
        g.setColour(juce::Colour(0x30fff0ca));g.drawEllipse(cx-r+i,cy-r+i,2*(r-i),2*(r-i),.5f);
    }
    const float a=start+pos*(end-start);
    g.setColour(juce::Colour(0xff35271a));g.drawLine(cx+std::sin(a)*r*.45f,cy-std::cos(a)*r*.45f,cx+std::sin(a)*r*.79f,cy-std::cos(a)*r*.79f,3);
    g.setColour(juce::Colour(0x75fff6d4));g.drawEllipse(cx-r,cy-r,2*r,2*r,1);
    if(slider.hasKeyboardFocus(true)||slider.isMouseOver()) {g.setColour(gold.withAlpha(.7f));g.drawEllipse(cx-r-6,cy-r-6,2*r+12,2*r+12,1.4f);}
}
GenLossEditor::GenLossEditor(GenLossProcessor& p):AudioProcessorEditor(p),processor(p) {
    setLookAndFeel(&look);addAndMakeVisible(content);setResizable(true,true);
    for(std::size_t i=0;i<sliders.size();++i) {
        const auto& spec=genloss::params[i];auto& s=sliders[i];content.addAndMakeVisible(s);s.setName(spec.label);s.setTitle(spec.label);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,18);
        s.setRotaryParameters(juce::MathConstants<float>::pi*1.2f,juce::MathConstants<float>::pi*2.8f,true);
        s.setDoubleClickReturnValue(true,spec.initial);s.setWantsKeyboardFocus(true);
        s.setTooltip(juce::String(spec.label)+": drag, arrow keys, or type a value. Double-click to reset.");
        content.addAndMakeVisible(labels[i]);labels[i].setText(spec.label,juce::dontSendNotification);labels[i].setJustificationType(juce::Justification::centred);labels[i].setColour(juce::Label::textColourId,cream);labels[i].setFont(juce::Font(11));
        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.state,spec.id,s));
    }
    sliders[0].setTooltip("Repeated record/playback generations. Clean at 0; 1–12 copies. STEP snaps to whole generations.");
    int id=1;for(auto name:{"Studio Master","Consumer Reel","Worn Archive","Dub Memory"})model.addItem(name,id++);
    speed.addItemList({"7.5 IPS","15 IPS","30 IPS"},1);
    id=1;for(const auto& pr:genloss::presets)preset.addItem(pr.name,id++);
    for(auto* box:{&model,&speed,&preset}) {content.addAndMakeVisible(*box);box->setWantsKeyboardFocus(true);}
    model.setTooltip("Original coloration profiles, not exact hardware emulations.");speed.setTooltip("Tape speed changes bandwidth and low-frequency contour.");
    modelAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,"model",model);
    speedAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,"speed",speed);
    preset.setSelectedId(processor.getCurrentProgram()+1,juce::dontSendNotification);
    preset.onChange=[this]{if(preset.getSelectedId()>0)processor.setCurrentProgram(preset.getSelectedId()-1);};
    content.addAndMakeVisible(step);stepAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.state,"stepped",step);
    content.addAndMakeVisible(motion);motion.setToggleState(processor.reducedMotion.load(),juce::dontSendNotification);
    motion.setTooltip("Reduced motion: freeze reel rotation and tape travel. Audio stays active.");motion.onClick=[this]{processor.reducedMotion.store(motion.getToggleState());};
    wearPattern.addItemList({"Oxide loss","Periodic dropout","Edge damage","Tape chew"},1);content.addAndMakeVisible(wearPattern);
    wearAttach=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,"wearPattern",wearPattern);
    for(int i=0;i<12;++i){auto n=std::size_t(i);auto& box=copyModels[n];box.addItemList({"Main model","Studio Master","Consumer Reel","Worn Archive","Dub Memory"},1);content.addAndMakeVisible(box);
        copyLabels[n].setText("COPY "+juce::String(i+1),juce::dontSendNotification);copyLabels[n].setColour(juce::Label::textColourId,cream);content.addAndMakeVisible(copyLabels[n]);
        copyAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,"copyModel"+juce::String(i+1),box));}
    for(int i=0;i<=12;++i){auto& b=history[std::size_t(i)];b.setButtonText(i==0?"CLEAN":juce::String(i));b.setTooltip("Audition this virtual generation with the current controls and copy chain.");content.addAndMakeVisible(b);
        b.onClick=[this,i]{auto* param=processor.state.getParameter("generation");param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(float(i)));param->endChangeGesture();};}
    for(auto* b:{&autoLevel,&tapeRun,&compact})content.addAndMakeVisible(*b);
    autoAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.state,"autoLevel",autoLevel);
    runAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.state,"tapeRun",tapeRun);
    autoLevel.setTooltip("Adaptive RMS matching, limited to +/-12 dB. Silence and transport ramps do not drive the matcher.");
    tapeRun.setTooltip("Start or brake the wet tape path. MIX can retain unprocessed audio while stopped.");
    compact.setToggleState(processor.compactView.load(),juce::dontSendNotification);compact.onClick=[this]{processor.compactView.store(compact.getToggleState());updateView();};
    content.addAndMakeVisible(render);content.addAndMakeVisible(cancelRender);content.addAndMakeVisible(renderStatus);
    renderStatus.setColour(juce::Label::textColourId,cream);renderStatus.setText("Render a mono/stereo recording to a new 24-bit WAV. Source audio is preserved.",juce::dontSendNotification);
    render.setTooltip("Choose an input WAV/AIFF and render it through a fresh REPRINT engine using the current settings. Import the result into your DAW to print another generation.");
    render.onClick=[this]{beginRender();};cancelRender.onClick=[this]{cancel.store(true);};cancelRender.setEnabled(false);
    updateView();lastTime=juce::Time::getMillisecondCounterHiRes();startTimerHz(30);
}
GenLossEditor::~GenLossEditor(){stopTimer();cancel.store(true);if(renderThread.joinable())renderThread.join();setLookAndFeel(nullptr);}
void GenLossEditor::updateView(){
    const int height=logicalHeight();setResizeLimits(784,int(height*.7),1568,int(height*1.4));
    if(auto* c=getConstrainer())c->setFixedAspectRatio(1120.0/height);
    const int width=getWidth()>0?juce::jlimit(784,1568,getWidth()):1008;setSize(width,int(width*height/1120.0));resized();
}
void GenLossEditor::resized() {
    content.setBounds(0,0,1120,logicalHeight());content.setTransform(juce::AffineTransform::scale(float(getWidth())/1120.f));
    model.setBounds(795,37,247,29);speed.setBounds(925,76,117,25);preset.setBounds(405,47,340,29);
    auto place=[this](int i,int cx,int cy,int diameter){sliders[std::size_t(i)].setBounds(cx-diameter/2,cy-diameter/2,diameter,diameter+20);labels[std::size_t(i)].setBounds(cx-65,cy+diameter/2+22,130,16);};
    place(1,135,491,78);place(2,305,491,78);place(3,475,491,78);place(8,645,491,78);place(4,815,491,78);place(5,985,491,78);
    place(6,135,615,78);place(7,305,615,78);place(0,560,610,126);place(9,815,615,78);place(10,985,615,78);
    place(12,735,686,42);place(11,895,686,42);step.setBounds(367,701,92,24);motion.setBounds(961,704,81,24);
    for(int i=0;i<13;++i)history[std::size_t(i)].setBounds(76+i*74,801,65,30);
    for(int i=0;i<12;++i){copyLabels[std::size_t(i)].setBounds(76+(i%6)*162,860+(i/6)*65,152,18);copyModels[std::size_t(i)].setBounds(76+(i%6)*162,880+(i/6)*65,152,27);}
    for(int i=13;i<21;++i)place(i,104+(i-13)*130,1055,65);
    wearPattern.setBounds(76,1153,195,29);autoLevel.setBounds(290,1153,146,29);tapeRun.setBounds(444,1153,130,29);compact.setBounds(585,1153,130,29);
    render.setBounds(728,1151,204,33);cancelRender.setBounds(943,1151,100,33);renderStatus.setBounds(76,1198,968,25);
    if(processor.compactView.load())for(int i=0;i<content.getNumChildComponents();++i){auto* c=content.getChildComponent(i);if(c->getY()>=440)c->setTopLeftPosition(c->getX(),c->getY()-322);}
}
void GenLossEditor::timerCallback() {
    const double now=juce::Time::getMillisecondCounterHiRes(),dt=juce::jlimit(0.0,.1,(now-lastTime)*.001);lastTime=now;
    if(processor.inputMeter.load()>.0003f)activityHold=12;else activityHold=juce::jmax(0,activityHold-1);
    const bool active=processor.transport.load()||activityHold>0;
    running+=(double(active)-running)*(1-std::exp(-dt/.18));
    if(!processor.reducedMotion.load()) {
        const double ips=std::array<double,3>{{7.5,15,30}}[std::size_t(juce::jlimit(0,2,int(processor.value("speed"))))];
        angle=std::fmod(angle+dt*running*processor.tapeVelocity.load()*ips*.18,juce::MathConstants<double>::twoPi);tapePhase=std::fmod(tapePhase+dt*running*processor.tapeVelocity.load()*ips*2,16.0);
    }
    vuL=juce::jmax(processor.leftMeter.load(),vuL*.88f);vuR=juce::jmax(processor.rightMeter.load(),vuR*.88f);
    for(int i=0;i<=12;++i)history[std::size_t(i)].setToggleState(std::abs(processor.value("generation")-i)<.05f,juce::dontSendNotification);
    for(int i=0;i<12;++i){const bool enabled=processor.value("generation")>i;copyModels[std::size_t(i)].setAlpha(enabled?1.f:.5f);}
    preset.setSelectedId(processor.getCurrentProgram()+1,juce::dontSendNotification);
    repaint();
}
void GenLossEditor::drawReel(juce::Graphics& g,float cx,float cy,float radius,int m,double rot) {
    const std::array<juce::Colour,4> colors{{juce::Colour(0xffc4c6bd),juce::Colour(0xff696b60),juce::Colour(0xff777568),juce::Colour(0xffbc914c)}};
    const std::array<juce::Colour,4> tape{{juce::Colour(0xff583820),juce::Colour(0xff74442a),juce::Colour(0xff33261b),juce::Colour(0xffab6630)}};
    const auto c=colors[std::size_t(m)];
    g.setColour(juce::Colour(0xff050807));g.fillEllipse(cx-radius-2,cy-radius+7,2*radius+4,2*radius+4);
    g.setGradientFill(juce::ColourGradient(c.brighter(.6f),cx-radius*.7f,cy-radius,c.darker(.5f),cx+radius,cy+radius,false));g.fillEllipse(cx-radius,cy-radius,2*radius,2*radius);
    const float pack=radius*.84f;
    g.setColour(tape[std::size_t(m)]);g.fillEllipse(cx-pack,cy-pack,2*pack,2*pack);
    for(float r=radius*.32f;r<pack;r+=2.7f) {g.setColour(juce::Colour(0x287f6746));g.drawEllipse(cx-r,cy-r,2*r,2*r,.8f);}
    g.setColour(c.withAlpha(m==1||m==3?.64f:1));g.drawEllipse(cx-radius+6,cy-radius+6,2*radius-12,2*radius-12,11);
    juce::Graphics::ScopedSaveState save(g);g.addTransform(juce::AffineTransform::rotation(float(rot),cx,cy));
    const int count=m==1||m==3?5:3;
    for(int i=0;i<count;++i) {
        const float a=float(i)*juce::MathConstants<float>::twoPi/float(count);
        juce::Path blade;blade.addRoundedRectangle(cx+radius*.29f,cy-radius*.13f,radius*.61f,radius*.26f,radius*.12f);
        blade.applyTransform(juce::AffineTransform::rotation(a,cx,cy));
        g.setColour(c);g.fillPath(blade);g.setColour(c.brighter(.6f));g.strokePath(blade,juce::PathStrokeType(1));
        juce::Path slot;slot.addRoundedRectangle(cx+radius*.43f,cy-radius*.08f,radius*.35f,radius*.16f,radius*.07f);slot.applyTransform(juce::AffineTransform::rotation(a,cx,cy));
        g.setColour(juce::Colour(0xff121613));g.fillPath(slot);g.setColour(c.darker(.5f));g.strokePath(slot,juce::PathStrokeType(2));
    }
    g.setGradientFill(juce::ColourGradient(c.brighter(.8f),cx-30,cy-30,c.darker(.4f),cx+35,cy+35,false));g.fillEllipse(cx-radius*.32f,cy-radius*.32f,radius*.64f,radius*.64f);
    g.setColour(m==2?juce::Colour(0xffb5a57d):cream);g.fillRoundedRectangle(cx-31,cy+17,62,16,2);
    g.setColour(juce::Colour(0xff292c24));g.setFont(juce::Font(8));g.drawText(m==2?"ARCHIVE • 1979":"GL / MAGNETIC",int(cx-32),int(cy+17),64,16,juce::Justification::centred);
    const auto hub=m==1?juce::Colour(0xffad7250):m==2?juce::Colour(0xff7c754c):m==3?juce::Colour(0xff252821):gold;
    g.setGradientFill(juce::ColourGradient(hub.brighter(.6f),cx-16,cy-18,hub.darker(.5f),cx+20,cy+20,false));
    if(m==1) {juce::Path hex;for(int i=0;i<6;++i){float a=float(i)*juce::MathConstants<float>::twoPi/6;float x=cx+21*std::cos(a),y=cy+21*std::sin(a);if(i==0)hex.startNewSubPath(x,y);else hex.lineTo(x,y);}hex.closeSubPath();g.fillPath(hex);}
    else g.fillEllipse(cx-20,cy-20,40,40);
    g.setColour(m==3?cream:juce::Colour(0xff25271f));g.fillEllipse(cx-7,cy-7,14,14);g.drawLine(cx-14,cy,cx+14,cy,2);
    if(m==2)for(int i=0;i<12;++i) {g.setColour(juce::Colour(0x60695538));g.drawLine(cx-radius*.6f+i*5,cy-radius*.6f+i*3,cx-radius*.3f+i*4,cy-radius*.7f+i*3,.8f);}
}
void GenLossEditor::drawMeter(juce::Graphics& g,float x,float y,float value,const char* label) {
    g.setColour(juce::Colour(0xff090c09));g.fillRoundedRectangle(x-3,y-3,92,65,6);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe8d7a4),x,y,juce::Colour(0xffae8e53),x,y+57,false));g.fillRoundedRectangle(x,y,86,57,3);
    g.setColour(juce::Colour(0xff3c3325));g.setFont(juce::Font(9));g.drawText(juce::String(label)+"   VU",int(x),int(y+2),86,13,juce::Justification::centred);
    juce::Path arc;arc.addCentredArc(x+43,y+56,34,34,0,-.8f,.8f,true);g.strokePath(arc,juce::PathStrokeType(.8f));
    for(int i=0;i<=8;++i) {float a=-.8f+float(i)*.2f;g.drawLine(x+43+std::sin(a)*31,y+56-std::cos(a)*31,x+43+std::sin(a)*35,y+56-std::cos(a)*35,1);}
    const float db=juce::Decibels::gainToDecibels(value,-60.f),a=juce::jmap(juce::jlimit(-36.f,3.f,db),-36.f,3.f,-.8f,.8f);
    g.setColour(juce::Colour(0xff77392a));g.drawLine(x+43,y+54,x+43+std::sin(a)*36,y+54-std::cos(a)*36,1.8f);
}
void GenLossEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff080b09));g.addTransform(juce::AffineTransform::scale(float(getWidth())/1120.f));
    int m=juce::jlimit(0,3,int(processor.value("model")));
    const std::array<juce::Colour,4> finishes{{juce::Colour(0xff333735),juce::Colour(0xff37352d),juce::Colour(0xff2e322d),juce::Colour(0xff3a3229)}};
    g.setGradientFill(juce::ColourGradient(finishes[std::size_t(m)],0,0,charcoal,0,430,false));g.fillRoundedRectangle(28,12,1064,float(logicalHeight()-24),12);
    for(int x:{6,1090}) {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff27180f),float(x),0,juce::Colour(0xff69492f),float(x+20),0,false));g.fillRoundedRectangle(float(x),8,24,float(logicalHeight()-16),7);
        for(int i=0;i<10;++i) {juce::Path path;path.startNewSubPath(float(x+2+i*2),12);path.cubicTo(float(x+12-i),240,float(x+26-i*2),480,float(x+3+i*2),746);g.setColour(juce::Colour(0x40ac794d));g.strokePath(path,juce::PathStrokeType(.8f));}
    }
    for(int x:{46,1074})for(int y:{30,logicalHeight()-30})screw(g,float(x),float(y));
    caption(g,"REPRINT",{73,35,295,40},32,juce::Justification::centredLeft);
    caption(g,"THE SOUND OF ANOTHER COPY",{75,79,305,20},10,juce::Justification::centredLeft);
    caption(g,"GENERATION TAPE EFFECT   /   0.2.0",{405,81,340,18},10);
    if(!processor.compactView.load()){
    g.setColour(juce::Colour(0xff0d110f));g.fillRoundedRectangle(72,118,976,322,10);g.setColour(juce::Colour(0xff4c4e40));g.drawRoundedRectangle(72,118,976,322,10,1);
    float radius=m==3?112.f:133.f;
    // Tape follows the lower takeoff points through two brass guides and a head block.
    juce::Path tape;tape.startNewSubPath(310-radius*.55f,270+radius*.76f);tape.lineTo(385,403);tape.lineTo(492,405);tape.lineTo(628,405);tape.lineTo(735,403);tape.lineTo(810+radius*.55f,270+radius*.76f);
    const std::array<juce::Colour,4> tapeColors{{juce::Colour(0xff6b4328),juce::Colour(0xff875336),juce::Colour(0xff4d3420),juce::Colour(0xffc07d3c)}};
    g.setColour(tapeColors[std::size_t(m)]);g.strokePath(tape,juce::PathStrokeType(5));
    if(running>.02&&!processor.reducedMotion.load()) {
        g.setColour(cream.withAlpha(.35f));
        for(float d=float(tapePhase);d<tape.getLength();d+=16) {auto pt=tape.getPointAlongPath(d);g.fillEllipse(pt.x-1,pt.y-1,2,2);}
    }
    drawReel(g,310,270,radius,m,angle);drawReel(g,810,270,radius,m,angle*1.08);
    caption(g,"GENERATION LOSS",{479,141,162,20},11);
    g.setColour(juce::Colour(0xff070c09));g.fillRoundedRectangle(496,174,128,70,5);g.setColour(gold.darker(.2f));g.drawRoundedRectangle(496,174,128,70,5,1.5f);
    float generation=processor.value("generation");if(processor.value("stepped")>.5f)generation=std::round(generation);
    const juce::String display=generation<.005f?"CLEAN":processor.value("stepped")>.5f?juce::String(int(generation)).paddedLeft('0',2):juce::String(generation,2);
    g.setColour(juce::Colour(0xffefa951));g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(),generation<.005f?22.f:36.f,juce::Font::plain));g.drawText(display,496,179,128,57,juce::Justification::centred);
    caption(g,"RECORD > PLAY > REPEAT",{477,252,166,24},8);
    drawMeter(g,467,298,vuL,"L");drawMeter(g,570,298,vuR,"R");
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffb8b9ad),492,380,juce::Colour(0xff4d5349),628,425,false));g.fillRoundedRectangle(491,380,138,45,7);
    for(int x:{385,735}) {g.setGradientFill(juce::ColourGradient(gold.brighter(.5f),float(x-10),393,gold.darker(.5f),float(x+10),414,false));g.fillEllipse(float(x-12),391,24,24);g.setColour(juce::Colour(0xff171d15));g.fillEllipse(float(x-4),399,8,8);}
    caption(g,m==2?"OXIDE / WORN":"MAGNETIC TRANSFER",{491,386,138,30},9);
    }
    juce::Graphics::ScopedSaveState lower(g);if(processor.compactView.load())g.addTransform(juce::AffineTransform::translation(0,-322));
    g.setColour(gold.withAlpha(.2f));g.drawLine(88,562,1032,562,1);
    g.setColour(running>.1?juce::Colour(0xffeeb361):juce::Colour(0xff534e35));g.fillEllipse(104,711,7,7);
    caption(g,processor.tapeVelocity.load()<.001f?"TAPE STOPPED":running>.1?"TAPE RUNNING":"TAPE IDLE",{123,703,190,23},10,juce::Justification::centredLeft);
    caption(g,"CLEAN > 12TH COPY",{470,715,180,21},9);
    caption(g,"GPLv3  /  Original models  /  CHOW-derived magnetics",{84,736,530,12},8);
    caption(g,"GENERATION HISTORY / AUDITION A COPY",{76,769,650,22},13,juce::Justification::centredLeft);
    caption(g,"MACHINE PER COPY / MAIN = INHERIT MODEL",{76,836,720,22},12,juce::Justification::centredLeft);
    caption(g,"TAPE DETAIL & TRANSPORT",{76,995,650,22},13,juce::Justification::centredLeft);
    caption(g,"WEAR PATTERN",{76,1125,195,20},10);
    caption(g,"AUTO MATCH "+juce::String(processor.matchDb.load(),1)+" dB   /   TAPE "+juce::String(processor.tapeVelocity.load(),2)+"x",{620,1230,425,18},10,juce::Justification::centredRight);
}

void GenLossEditor::beginRender(){
    if(rendering.load())return;
    chooser=std::make_unique<juce::FileChooser>("Choose the recording to reprint",juce::File{},"*.wav;*.aif;*.aiff");
    auto safe=juce::Component::SafePointer<GenLossEditor>(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& input){
        if(!safe)return;auto source=input.getResult();if(!source.existsAsFile())return;
        juce::MessageManager::callAsync([safe,source]{
            if(!safe)return;
            safe->chooser=std::make_unique<juce::FileChooser>("Save a new REPRINT WAV",source.getSiblingFile(source.getFileNameWithoutExtension()+"-REPRINT.wav"),"*.wav");
            safe->chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,[safe,source](const juce::FileChooser& output){
                if(!safe)return;const auto dest=output.getResult();if(dest==juce::File{})return;
                if(dest.exists()){safe->renderStatus.setText("Choose a new filename; existing files are preserved.",juce::dontSendNotification);return;}
                const auto settings=safe->processor.snapshot();if(safe->renderThread.joinable())safe->renderThread.join();
                safe->cancel.store(false);safe->rendering.store(true);safe->render.setEnabled(false);safe->cancelRender.setEnabled(true);
                safe->renderStatus.setText("Printing audio in the background...",juce::dontSendNotification);
                auto* self=safe.getComponent();
                safe->renderThread=std::thread([safe,self,source,dest,settings]{
                    const auto result=GenLossProcessor::renderFile(source,dest,settings,self->cancel);
                    juce::MessageManager::callAsync([safe,dest,result]{if(!safe)return;safe->rendering.store(false);safe->render.setEnabled(true);safe->cancelRender.setEnabled(false);safe->renderStatus.setText(result.wasOk()?"Printed: "+dest.getFullPathName():result.getErrorMessage(),juce::dontSendNotification);});
                });
            });
        });
    });
}
