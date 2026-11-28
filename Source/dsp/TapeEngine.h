// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "MagneticHysteresis.h"
#include <array>
#include <vector>
#include <cstdint>

namespace genloss {
constexpr double pi=3.14159265358979323846;
struct Parameters {
    float generation=1, drive=3, bias=.5f, age=.15f, wow=.1f, flutter=.08f;
    float wear=.08f, noise=.12f, bump=.2f, width=1, mix=1, output=0;
    float hum=0, drift=1, softness=0, hfLoss=0, transportRate=1, brake=.6f, startup=.6f, humHz=60;
    int speed=1, model=0, wearPattern=0; bool stepped=false, autoLevel=false, tapeRun=true;
    // -1 inherits the main model; each slot is one virtual copy, including grouped cells.
    std::array<int,12> copyModels{{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};
};
struct Model { double cutoff, drive, hiss, wobble, wear, bump; };
inline constexpr std::array<Model,4> models {{{19000,1,.7,.6,.35,.7},
    {13500,1.12,1.1,1.1,.8,1},{9500,1.2,1.6,1.4,1.5,.8},{7500,1.3,1.9,1.8,1.1,1.2}}};
class TapeEngine {
    struct Stage {
        MagneticHysteresis magnet;
        double low=0, pre=0, de=0, env=0, dcX=0, dcY=0, soft=0;
        double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
        double a=0, tone=0, dcA=0, attack=0, release=0, makeup=1, softA=1;
        double dropout=1, target=1; int countdown=0;
        double weight=0, passes=1, noise=0, wear=0, bump=0;
    };
    std::array<std::array<Stage,4>,2> stage{};
    std::array<std::vector<double>,2> wetRing, dryRing;
    std::array<double,2> drift{}, driftTarget{}, wobble{}, wobbleTarget{};
    double sr=48000, phase=0, smoothing=0, gain=1, gen=1, wow=0, flutter=0, width=1, mix=1;
    double outputGain=1, driveGain=1, dropSlew=0, driftSlew=0, wobbleSlew=0;
    std::size_t write=0, ringSize=0; int baseDelay=480, control=0, driftCount=0;
    uint32_t rng=0x63726f70;
    Parameters target{}, current{};
    double matchDry=0, matchWet=0, matchGain=1, meterSlew=0, matchSlew=0;
    double velocity=1, transportPhase=0, transportBlend=0, humPhase=0;
    Model cellModel(int cell) const noexcept {
        const double passes=gen>4?gen/4:1;
        const double begin=cell*passes, end=std::min(gen,(cell+1)*passes);
        Model m{0,0,0,0,0,0};double total=0;
        for(int copy=0;copy<12;++copy){
            const double weight=std::max(0.0,std::min(end,double(copy+1))-std::max(begin,double(copy)));
            const int index=current.copyModels[std::size_t(copy)];
            const auto& v=models[std::size_t(index<0?current.model:index)];
            m.cutoff+=v.cutoff*weight;m.drive+=v.drive*weight;m.hiss+=v.hiss*weight;
            m.wobble+=v.wobble*weight;m.wear+=v.wear*weight;m.bump+=v.bump*weight;total+=weight;
        }
        if(total<=0)return models[std::size_t(current.model)];
        m.cutoff/=total;m.drive/=total;m.hiss/=total;m.wobble/=total;m.wear/=total;m.bump/=total;return m;
    }
    double random() noexcept {
        rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
        return double(rng)/4294967295.0*2-1;
    }
    static double finite(float v,double fallback) noexcept {return std::isfinite(v)?v:fallback;}
    double read(const std::vector<double>& ring,double delay) const noexcept {
        const double pos=double(write)+double(ringSize)-delay;
        auto index=std::size_t(pos); const double frac=pos-double(index);
        return ring[index%ringSize]*(1-frac)+ring[(index+1)%ringSize]*frac;
    }
    void cook() noexcept {
        auto follow=[this](float& c,float t){c+=float((t-c)*smoothing);};
        follow(current.generation,target.generation); follow(current.drive,target.drive);
        follow(current.bias,target.bias);follow(current.age,target.age);
        follow(current.wow,target.wow);follow(current.flutter,target.flutter);
        follow(current.wear,target.wear);follow(current.noise,target.noise);
        follow(current.bump,target.bump);follow(current.width,target.width);
        follow(current.mix,target.mix);follow(current.output,target.output);
        follow(current.hum,target.hum);follow(current.drift,target.drift);follow(current.softness,target.softness);follow(current.hfLoss,target.hfLoss);
        follow(current.transportRate,target.transportRate);follow(current.brake,target.brake);follow(current.startup,target.startup);follow(current.humHz,target.humHz);
        current.model=target.model;current.speed=target.speed;current.stepped=target.stepped;
        current.copyModels=target.copyModels;current.wearPattern=target.wearPattern;current.autoLevel=target.autoLevel;current.tapeRun=target.tapeRun;
        
        gen=current.generation; driveGain=std::pow(10.0,current.drive/20.0);
        outputGain=std::pow(10.0,current.output/20.0);mix=current.mix;width=current.width;
        const double speed=std::array<double,3>{{.62,1,1.28}}[std::size_t(current.speed)];
        double motionModel=0;for(int c=0;c<4;++c)motionModel+=cellModel(c).wobble*.25;
        wow=current.wow*motionModel*std::sqrt(gen)*(.6+current.age);
        flutter=current.flutter*motionModel*std::sqrt(gen)*(.6+current.age);
        for(int ch=0;ch<2;++ch) for(int i=0;i<4;++i) {
            auto& s=stage[std::size_t(ch)][std::size_t(i)];
            const auto model=cellModel(i);
            s.weight=std::clamp(gen-i,0.0,1.0);
            s.passes=gen>4?gen/4:1;
            // Four stateful transfer cells: exact count at 1..4, grouped after 4.
            const double variance=1+.035*std::sin(double(i*7+ch*3));
            const double fc=std::clamp(model.cutoff*speed*std::pow(.16,double(current.hfLoss))/(1+.17*current.age*s.passes+.10*(s.passes-1)),800.0,.43*sr);
            s.a=1-std::exp(-2*pi*fc/sr);
            s.tone=1-std::exp(-2*pi*2800/sr);
            s.softA=1-std::exp(-1/(sr*(.00002+.002*current.softness)));
            s.dcA=std::exp(-2*pi*12/sr);
            s.attack=1-std::exp(-1/(.0015*sr)); s.release=1-std::exp(-1/(.08*sr));
            const double sat=.18+.20*current.age+.055*(s.passes-1);
            const double magneticDrive=std::clamp(.5*model.drive*variance*(1+.08*(s.passes-1)),.2,.85);
            s.magnet.cook(magneticDrive,current.bias,std::min(sat,.8));
            // Normalize the low-field Langevin slope and reversible fraction.
            // Without this compensation serial cells unintentionally erase level.
            const double reversible=std::clamp(std::sqrt(1-std::min(double(current.bias),.99))-.01,.01,.98);
            s.makeup=3/(.01+6*magneticDrive)/(.35+.65*reversible);
            s.noise=.0015*current.noise*model.hiss*std::sqrt(s.passes)*(1+2*current.age);
            s.wear=current.wear*model.wear*(.2+current.age)*s.passes;
            s.bump=current.bump*model.bump*.25;
            // RBJ peaking contour: a resonant low-frequency head-bump approximation.
            const double omega=2*pi*(55+current.speed*23)/sr;
            const double A=std::pow(10.0,s.bump*12/40),alphaB=std::sin(omega)/2;
            const double inv=1/(1+alphaB/A),cosw=std::cos(omega);
            s.b0=(1+alphaB*A)*inv;s.b1=-2*cosw*inv;s.b2=(1-alphaB*A)*inv;
            s.a1=-2*cosw*inv;s.a2=(1-alphaB/A)*inv;
        }
    }
public:
    void prepare(double rate, uint32_t seed=0x63726f70) {
        sr=std::clamp(rate,8000.0,384000.0);rng=seed?seed:1;
        baseDelay=int(std::ceil(.01*sr));ringSize=std::size_t(std::ceil(sr*.14))+8;
        for(auto& r:wetRing)r.assign(ringSize,0);for(auto& r:dryRing)r.assign(ringSize,0);
        stage={};for(auto& channel:stage)for(auto& s:channel)s.magnet.prepare(sr);
        write=0;phase=0;control=0;driftCount=0;drift={};driftTarget={};wobble={};wobbleTarget={};
        current=target;velocity=current.tapeRun?current.transportRate:0;transportPhase=0;transportBlend=0;humPhase=0;
        matchDry=matchWet=0;matchGain=1;meterSlew=1-std::exp(-1/(.3*sr));matchSlew=1-std::exp(-1/(.5*sr));
        smoothing=1-std::exp(-64/(.04*sr));
        dropSlew=1-std::exp(-1/(.004*sr));driftSlew=1-std::exp(-1/(.12*sr));wobbleSlew=1-std::exp(-1/(.025*sr));cook();
    }
    int latency() const noexcept {return baseDelay;}
    double tapeVelocity() const noexcept {return velocity;}
    double levelMatchGain() const noexcept {return matchGain;}
    void setParameters(Parameters p) noexcept {
        p.generation=float(std::clamp(finite(p.generation,1),0.0,12.0));
        if(p.stepped)p.generation=std::round(p.generation);
        p.drive=float(std::clamp(finite(p.drive,0),-12.0,24.0));
        p.output=float(std::clamp(finite(p.output,0),-24.0,12.0));
        for(auto* v:{&p.bias,&p.age,&p.wow,&p.flutter,&p.wear,&p.noise,&p.bump,&p.mix,&p.hum,&p.softness,&p.hfLoss})
            *v=float(std::clamp(finite(*v,0),0.0,1.0));
        p.width=float(std::clamp(finite(p.width,1),0.0,2.0));
        p.drift=float(std::clamp(finite(p.drift,1),0.0,2.0));
        p.transportRate=float(std::clamp(finite(p.transportRate,1),.25,2.0));
        p.brake=float(std::clamp(finite(p.brake,.6),.05,4.0));p.startup=float(std::clamp(finite(p.startup,.6),.05,4.0));
        p.humHz=float(std::clamp(finite(p.humHz,60),50.0,60.0));p.wearPattern=std::clamp(p.wearPattern,0,3);
        for(auto& m:p.copyModels)m=std::clamp(m,-1,3);
        p.speed=std::clamp(p.speed,0,2);p.model=std::clamp(p.model,0,3);target=p;
    }
    std::array<float,2> process(float left,float right) noexcept {
        if((control++&63)==0)cook();
        std::array<double,2> in{{std::isfinite(left)?left:0,std::isfinite(right)?right:0}}, result{};
        if(--driftCount<=0) {
            driftCount=int(sr*.031);
            for(int ch=0;ch<2;++ch) {driftTarget[std::size_t(ch)]=random();wobbleTarget[std::size_t(ch)]=random();}
        }
        phase+=1/sr;if(phase>600)phase-=600;
        humPhase=std::fmod(humPhase+current.humHz/sr,1.0);
        const double desired=current.tapeRun?current.transportRate:0;
        const double seconds=desired<velocity?current.brake:current.startup;
        const double stepVelocity=1/(seconds*sr);
        velocity+=std::clamp(desired-velocity,-stepVelocity,stepVelocity);
        transportBlend+=((std::abs(velocity-1)>.0001?1.0:0.0)-transportBlend)*(.002);
        const double grain=sr*.06;
        transportPhase=std::fmod(transportPhase+(1-velocity)/grain+1.0,1.0);
        for(int ch=0;ch<2;++ch) {
            const auto cidx=std::size_t(ch);
            double x=in[cidx]*driveGain;
            int cell=0;
            for(auto& s:stage[cidx]) {
                const int cellIndex=cell++;
                const double previous=x;
                // Shelving emphasis before nonlinear magnetisation; complementary deemphasis after.
                s.pre+=s.tone*(x-s.pre);const double emphasized=x+.22*(x-s.pre);
                double y=s.magnet.process(emphasized)*s.makeup;
                s.de+=s.tone*(y-s.de);y=(y+.22*s.de)/1.22;
                const double peak=std::abs(y);
                s.env+=(peak>s.env?s.attack:s.release)*(peak-s.env);
                y/=1+.07*s.passes*std::max(0.0,s.env-.3);
                s.low+=s.a*(y-s.low);y=s.low;
                const double peaked=s.b0*y+s.z1;
                s.z1=s.b1*y-s.a1*peaked+s.z2;s.z2=s.b2*y-s.a2*peaked;y=peaked;
                if(--s.countdown<=0) {
                    s.countdown=int(sr*(.012+.10*(random()+1)*.5));
                    s.target=random()+1<s.wear*.10?std::max(.15,1-s.wear*(.2+.3*(random()+1))):1;
                }
                s.dropout+=(s.target-s.dropout)*dropSlew;
                double wearGain=s.dropout;
                const double t=std::fmod(phase*(.65+.07*cellIndex)+.13*cellIndex+.012*ch,1.0);
                if(current.wearPattern==1)wearGain=1-std::clamp(s.wear,0.0,.95)*std::exp(-std::pow((t-.5)/.045,2));
                if(current.wearPattern==2)wearGain=1-std::clamp(s.wear,0.0,.9)*(.3+.7*ch)*std::pow(.5+.5*std::sin(2*pi*t),8);
                if(current.wearPattern==3)wearGain=std::max(.05,s.dropout*(1-std::clamp(s.wear,0.0,.95)*std::pow(.5+.5*std::sin(2*pi*t*3),3)));
                s.soft+=s.softA*(y-s.soft);
                y+=(s.soft-y)*current.softness;
                y=y*wearGain+s.noise*random();
                const double dc=y-s.dcX+s.dcA*s.dcY;s.dcX=y;s.dcY=dc;
                x=previous+s.weight*(dc-previous);
            }
            // Generation zero is clean: DRIVE has no effect until a transfer is engaged.
            x=in[cidx]+std::min(gen,1.0)*(x-in[cidx]);
            x+=std::min(gen,1.0)*current.hum*.002*std::sqrt(gen)*(std::sin(2*pi*humPhase)+.25*std::sin(4*pi*humPhase));
            wetRing[cidx][write]=x;dryRing[cidx][write]=in[cidx];
            drift[cidx]+=(driftTarget[cidx]-drift[cidx])*driftSlew;
            wobble[cidx]+=(wobbleTarget[cidx]-wobble[cidx])*wobbleSlew;
            const double movement=wow*(.00055*std::sin(2*pi*.61*phase+.09*ch)+.00016*wobble[cidx])
                +flutter*.000075*std::sin(2*pi*8.37*phase+.37*ch)+current.age*gen*.000009*current.drift*drift[cidx];
            const double base=std::clamp(baseDelay+movement*sr,2.0,double(baseDelay*2-2));
            const double normal=read(wetRing[cidx],base);
            const double second=std::fmod(transportPhase+.5,1.0),a=.5-.5*std::cos(2*pi*transportPhase);
            const double shifted=a*read(wetRing[cidx],base+transportPhase*grain)+(1-a)*read(wetRing[cidx],base+second*grain);
            const double wet=(normal+(shifted-normal)*transportBlend)*std::clamp(velocity*4,0.0,1.0);
            result[cidx]=wet;
        }
        const double mid=(result[0]+result[1])*.5,side=(result[0]-result[1])*.5*width;
        result={{mid+side,mid-side}};
        const double dryL=read(dryRing[0],baseDelay),dryR=read(dryRing[1],baseDelay);
        matchDry+=meterSlew*((dryL*dryL+dryR*dryR)*.5-matchDry);
        matchWet+=meterSlew*((result[0]*result[0]+result[1]*result[1])*.5-matchWet);
        double matchTarget=1;
        // Freeze matching while braking/stopped; never amplify a silent track's hiss.
        if(current.autoLevel&&gen>.001&&matchDry>1.e-7&&matchWet>1.e-10&&std::abs(velocity-1)<.001)
            matchTarget=std::clamp(std::sqrt(matchDry/matchWet),.25,4.0);
        else if(current.autoLevel&&gen>.001)matchTarget=matchGain;
        matchGain+=matchSlew*(matchTarget-matchGain);
        std::array<float,2> out{};
        for(std::size_t ch=0;ch<2;++ch) {
            double x=(read(dryRing[ch],baseDelay)*(1-mix)+result[ch]*matchGain*mix)*outputGain;
            out[ch]=float(std::isfinite(x)?x:0);
        }
        write=(write+1)%ringSize;return out;
    }
};
}
