// SPDX-License-Identifier: GPL-3.0-only
#include "dsp/TapeEngine.h"
#include <iostream>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <string>
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
double rms(genloss::Parameters p,double frequency,bool silence=false) {
    genloss::TapeEngine e;e.setParameters(p);e.prepare(96000);
    double sum=0;for(int n=0;n<96000;++n){float x=silence?0:float(.15*std::sin(2*genloss::pi*frequency*n/96000));auto y=e.process(x,x);if(n>24000)sum+=double(y[0])*y[0];}
    return std::sqrt(sum/71999);
}
int main() {
 try {
    int checks=0;
    for(double sr:{44100.,48000.,96000.,192000.})for(int m=0;m<4;++m)for(float gen:{0.f,1.f,4.f,12.f}) {
        genloss::TapeEngine e;genloss::Parameters p;p.model=m;p.generation=gen;p.drive=24;p.bias=.99f;p.age=1;p.wear=1;p.noise=1;p.wow=1;p.flutter=1;p.bump=1;
        e.setParameters(p);e.prepare(sr);
        for(int n=0;n<12000;++n){const auto y=e.process(float(1.5*std::sin(n*.17)),float(std::sin(n*.13)));require(std::isfinite(y[0])&&std::isfinite(y[1]),"Non-finite output");require(std::abs(y[0])<32&&std::abs(y[1])<32,"Unbounded output");}
        ++checks;
    }
    genloss::Parameters dry;dry.mix=0;dry.output=0;
    genloss::TapeEngine d;d.setParameters(dry);d.prepare(48000);
    for(int i=0;i<2000;++i){auto y=d.process(i==0?1.f:0,0);require(std::abs(y[0]-(i==d.latency()?1.f:0.f))<1.e-6,"Dry latency/identity");}++checks;
    genloss::Parameters clean;clean.generation=0;clean.noise=1;clean.drive=24;
    genloss::TapeEngine c;c.setParameters(clean);c.prepare(48000);
    for(int i=0;i<2000;++i){auto y=c.process(i==0?.5f:0,0);require(std::abs(y[0]-(i==c.latency()?.5f:0.f))<1.e-6,"Clean generation identity");}++checks;
    genloss::Parameters a;a.generation=1;a.noise=0;a.wear=0;a.wow=0;a.flutter=0;a.bump=0;a.age=.5f;
    auto b=a;b.generation=12;
    const double hf1=rms(a,12000)/rms(a,1000),hf12=rms(b,12000)/rms(b,1000);
    require(hf12<hf1*.85,"Generations must accumulate HF loss");++checks;
    auto third=a;third.generation=3;
    const double level1=rms(a,1000),level3=rms(third,1000);
    require(level3>level1*.35&&level3<level1*2,"Serial copies must preserve usable nominal level");++checks;
    a.noise=.8f;b.noise=.8f;const auto hiss1=rms(a,0,true),hiss12=rms(b,0,true);
    require(hiss12>hiss1*1.2,"Generations must accumulate independent noise");++checks;
    auto bumpOff=a;bumpOff.generation=1;bumpOff.noise=0;bumpOff.bump=0;
    auto bumpOn=bumpOff;bumpOn.bump=1;
    require(rms(bumpOn,78)>rms(bumpOff,78)*1.1,"Head bump must boost its resonant band");++checks;
    genloss::TapeEngine e1,e2;e1.setParameters(b);e2.setParameters(b);e1.prepare(48000,123);e2.prepare(48000,123);
    for(int n=0;n<2000;++n)require(e1.process(.1f,-.1f)==e2.process(.1f,-.1f),"Seed repeatability");++checks;
    genloss::TapeEngine whole,chunk;whole.setParameters(b);chunk.setParameters(b);whole.prepare(48000,77);chunk.prepare(48000,77);
    std::array<std::array<float,2>,2048> reference{};
    for(int i=0;i<2048;++i)reference[std::size_t(i)]=whole.process(float(std::sin(i*.1)),0);
    for(int start=0;start<2048;start+=17){chunk.setParameters(b);for(int i=start;i<std::min(2048,start+17);++i)require(reference[std::size_t(i)]==chunk.process(float(std::sin(i*.1)),0),"Block-size independence");}++checks;
    b.generation=3.6f;b.stepped=true;a=b;a.generation=4;
    e1.setParameters(a);e2.setParameters(b);e1.prepare(48000,7);e2.prepare(48000,7);
    for(int n=0;n<1500;++n)require(e1.process(.1f,.2f)==e2.process(.1f,.2f),"Stepped rounding");++checks;
    e1.prepare(48000);b.generation=std::numeric_limits<float>::quiet_NaN();b.model=99;b.speed=-9;e1.setParameters(b);
    for(int n=0;n<12000;++n){auto y=e1.process(std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN());require(std::isfinite(y[0])&&std::isfinite(y[1]),"Invalid-input recovery");}++checks;
    genloss::MagneticHysteresis h;h.prepare(96000);h.cook(.2,.5,.25);double area=0,prev=0;
    for(int i=0;i<9600;++i){double x=.5*std::sin(i*.02),y=h.process(x);if(i>4800)area+=y*(x-prev);prev=x;}
    require(std::abs(area)>.01,"Magnetisation must exhibit a hysteresis loop");++checks;
    auto begin=std::chrono::steady_clock::now();e1.prepare(96000);b.generation=12;b.model=2;e1.setParameters(b);
    for(int n=0;n<96000;++n)e1.process(.1f,-.1f);
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
    std::cout<<"PASS "<<checks<<" DSP scenarios\nHF ratio first="<<hf1<<" twelfth="<<hf12<<"\nNominal level first="<<level1<<" third="<<level3<<"\nHiss first="<<hiss1<<" twelfth="<<hiss12<<"\n96k stereo / 12 generations: "<<elapsed<<" seconds per second of audio\n";
    return 0;
 }catch(const std::exception& ex){std::cerr<<"FAIL: "<<ex.what()<<'\n';return 1;}
}
