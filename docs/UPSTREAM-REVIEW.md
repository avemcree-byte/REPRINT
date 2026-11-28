# Upstream review before implementation

Reviewed local CHOW checkout at revision `604372e4ffd9690c3e283362e4598cb43edbb475` before writing DSP. Repository LICENSE is GNU GPL Version 3. Upstream README credits Jatin Chowdhury's DAFx 2019 physical modelling work and separate GUI contributors. This application does not copy that GUI.

CHOW HysteresisOps defines Langevin magnetisation, reversible fraction, pinning/coercivity and coupling; HysteresisProcessing provides RK2/RK4/Newton/STN solvers and state history. The new scalar core adapts the Langevin derivative and RK2 steps. Near zero it uses a Taylor expansion to avoid inverse-zero/coth cancellation. It adds symmetric finite-state guards. It drops STN model weights, SIMD, CHOW parameter types and JUCE dependencies. Source files identify the derivation and modifications.

CHOW LossFilter computes spacing, thickness and gap frequency responses and a head bump. The MVP uses progressively cascaded lowpass losses and a resonant peaking contour instead of copying the FIR loss implementation. This is a technical compromise, not identical physical tape geometry. WowFlutterProcessor applies variable delay; this MVP independently implements a bounded fractional-delay bank with slow/faster modulation. CHOW DegradeProcessor and Chew/Dropout show separate noise/filter and smoothed nonlinear degradation paths; this product implements its own serial-generation stochastic noise and oxide/dropout envelopes.

JUCE 7.0.12 is pinned at `4f43011b96eb0636104cb3e433894cda98243626`. Its module headers explicitly offer GPLv3; its bundled VST3 SDK offers GPLv3. All original dependency notices are in vendor/JUCE inside the source archive. JUCE 8 was inspected and deliberately not adopted because its open-source module option is AGPLv3. No commercial-license eligibility is assumed.

Primary sources: https://github.com/jatinchowdhury18/AnalogTapeModel ; https://github.com/juce-framework/JUCE/tree/7.0.12 . This documented license route is intended to preserve GPLv3-compatible source distribution, not to clear a future closed-source business model.
