// SPDX-License-Identifier: GPL-3.0-only
// Adapted from CHOW Tape Model by Jatin Chowdhury and contributors.
// Upstream: AnalogTapeModel, commit 604372e4ffd9690c3e283362e4598cb43edbb475.
// Derived from HysteresisOps.h / HysteresisProcessing.h / .cpp.
// Changes (2026-10-05): standalone scalar RK2, bounded symmetric state,
// analytic near-zero Langevin expansion, no JUCE/SIMD/STN dependencies.
#pragma once
#include <algorithm>
#include <cmath>
namespace genloss {
class MagneticHysteresis {
    double m=0, h=0, hd=0, dt=1.0/96000, ms=1, a=.3, c=.2;
    static constexpr double alpha=.0016, k=.47875;
    double derivative(double magnet, double field, double rate) const noexcept {
        const double q=(field+alpha*magnet)/a;
        double l, lp;
        if(std::abs(q)<.01) {
            l=q/3-q*q*q/45;
            lp=1.0/3-q*q/15;
        } else {
            const double coth=1/std::tanh(q);
            l=coth-1/q; lp=1/(q*q)-coth*coth+1;
        }
        const double delta=rate>=0?1:-1;
        const double diff=ms*l-magnet;
        const double irreversible=(delta*diff>0)?(1-c)*diff/((1-c)*delta*k-alpha*diff):0;
        return rate*(irreversible+c*ms/a*lp)/(1-alpha*c*ms/a*lp);
    }
public:
    void prepare(double sr) noexcept {dt=1/sr; reset();}
    void reset() noexcept {m=h=hd=0;}
    void cook(double drive,double bias,double saturation) noexcept {
        ms=.5+1.5*(1-saturation);
        a=ms/(.01+6*drive);
        c=std::clamp(std::sqrt(1-std::clamp(bias,0.0,.99))-.01,.01,.98);
    }
    double process(double field) noexcept {
        field=std::clamp(field,-4.0,4.0);
        const double rate=1.75/dt*(field-h)-.75*hd;
        const double k1=dt*derivative(m,h,hd);
        const double k2=dt*derivative(m+.5*k1,.5*(field+h),.5*(rate+hd));
        const double next=m+k2;
        if(!std::isfinite(next)||std::abs(next)>20) {reset();return 0;}
        // Magnetisation cannot exceed saturation magnetisation. The bound also
        // prevents explicit-solver overshoot under extreme host automation.
        m=std::clamp(next,-ms,ms); h=field; hd=rate;
        return m;
    }
};
}
