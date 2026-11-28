// SPDX-License-Identifier: GPL-3.0-only
#include "dsp/TapeEngine.h"
#include <iostream>
#include <stdexcept>
#include <vector>
void check(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
std::vector<float> signal(genloss::Parameters p,double hz=1000,bool silent=false,int count=96000){
 genloss::TapeEngine e;e.setParameters(p);e.prepare(48000,41);std::vector<float> data;data.reserve(std::size_t(count));
 for(int n=0;n<count;++n)data.push_back(e.process(silent?0:float(.12*std::sin(2*genloss::pi*hz*n/48000)),silent?0:float(.12*std::sin(2*genloss::pi*hz*n/48000)))[0]);return data;
}
double energy(const std::vector<float>& a){double sum=0;for(std::size_t i=a.size()/2;i<a.size();++i)sum+=a[i]*a[i];return std::sqrt(sum/(a.size()-a.size()/2));}
double difference(const std::vector<float>& a,const std::vector<float>& b){double sum=0;for(std::size_t i=a.size()/2;i<a.size();++i)sum+=std::abs(a[i]-b[i]);return sum/a.size();}
int main(){try{
 genloss::Parameters p;p.noise=p.wear=p.wow=p.flutter=p.bump=p.age=0;p.generation=1;p.drive=0;
 auto base=signal(p);auto explicitMain=p;explicitMain.copyModels.fill(0);check(base==signal(explicitMain),"Inherited chain differs from explicit main machine");
 auto unused=p;unused.copyModels[11]=3;check(base==signal(unused),"An unused copy changes an earlier generation");
 auto mixed=p;mixed.copyModels[0]=3;check(difference(base,signal(mixed))>.00001,"Per-copy machine must change sound");
 auto loss=p;loss.hfLoss=1;check(energy(signal(loss,12000))<energy(signal(p,12000))*.4,"HF loss should darken the signal");
 auto soft=p;soft.softness=1;check(energy(signal(soft,8000))<energy(signal(p,8000))*.5,"Transient softness should soften fast changes");
 auto hum=p;hum.hum=1;hum.humHz=50;auto hiss=signal(hum,0,true);check(energy(hiss)>.0005,"Hum missing on silent input");
 double at50=0,at60=0;for(int n=48000;n<96000;++n){at50+=hiss[std::size_t(n)]*std::sin(2*genloss::pi*50*(n-480)/48000);at60+=hiss[std::size_t(n)]*std::sin(2*genloss::pi*60*(n-480)/48000);}
 check(std::abs(at50)>std::abs(at60)*10,"Hum frequency selection is ineffective");
 auto wear=p;wear.age=1;wear.wear=1;wear.generation=5;auto oxide=signal(wear);
 for(int pattern=1;pattern<=3;++pattern){wear.wearPattern=pattern;check(difference(oxide,signal(wear))>.0001,"Wear patterns must differ");}
 auto level=p;level.generation=2;level.drive=6;level.autoLevel=true;const auto matched=energy(signal(level,1000,false,192000));
 check(std::abs(matched-(.12/std::sqrt(2.0)))<.012,"Auto level match failed to approach the input level");
 genloss::TapeEngine transport;transport.setParameters(p);transport.prepare(48000);auto stopped=p;stopped.tapeRun=false;stopped.brake=.05f;transport.setParameters(stopped);
 double last=0;for(int n=0;n<48000;++n){auto y=transport.process(.2f,.2f);if(n>40000)last+=std::abs(y[0]);}check(last<.001&&transport.tapeVelocity()<.001,"Tape stop did not reach silence");
 auto start=p;start.transportRate=2;start.startup=.05f;transport.setParameters(start);double output=0;
 for(int n=0;n<48000;++n){auto y=transport.process(float(.12*std::sin(n*.13)),.1f);check(std::isfinite(y[0]),"Start/ramp produced invalid audio");if(n>40000)output+=std::abs(y[0]);}
 check(output>1&&std::abs(transport.tapeVelocity()-2)<.001,"Tape restart/rate failed");
 auto pitch=p;pitch.generation=0;pitch.transportRate=2;auto sped=signal(pitch,1000,false,144000);int crossings=0;
 for(std::size_t n=96001;n<sped.size();++n)if(sped[n-1]<=0&&sped[n]>0)++crossings;
 check(crossings>1900&&crossings<2100,"2x tape rate did not shift a 1 kHz tone to 2 kHz");
 for(double rate:{44100.,96000.})for(int pattern=0;pattern<4;++pattern)for(float generation:{0.f,3.f,12.f}){
  genloss::Parameters x;x.generation=generation;x.hfLoss=x.softness=x.hum=x.wear=x.age=1;x.drift=2;x.autoLevel=true;x.wearPattern=pattern;x.transportRate=.25f;
  for(int i=0;i<12;++i)x.copyModels[std::size_t(i)]=i%4;
  genloss::TapeEngine e;e.setParameters(x);e.prepare(rate);for(int n=0;n<12000;++n){auto y=e.process(float(std::sin(n*.17)),float(std::cos(n*.19)));check(std::isfinite(y[0])&&std::abs(y[0])<32,"New controls produced unstable audio");}
 }
 std::cout<<"PASS copy-chain isolation, HF loss, transient softness, hum spectrum, four wear styles, auto matching, tape stop/start/rate and 24 stress combinations\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
