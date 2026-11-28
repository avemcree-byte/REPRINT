# Verification — October 5, 2026

REPRINT 0.1.1 update: renamed native binaries and UI compiled successfully, both test suites passed again, and pluginval strictness 10 passed on REPRINT.vst3 (seed 63726). Current log: validation/pluginval-reprint-windows-level10.txt. Earlier GEN LOSS validation logs are retained as historical evidence. Installer-specific checks and platform limitations are in ../installer/VALIDATION.md.

Windows x64 Release compiled with Visual Studio Build Tools 2026 (MSVC 19.51), CMake/Ninja and pinned JUCE 7.0.12. VST3 bundle, standalone application, editor PNG exporter, audio comparison renderer and both test executables built successfully. No macOS machine was available, so macOS universal VST3/AU compilation and `auval` remain unverified. CI workflow is supplied but has not been dispatched.

## Passed automated checks

75 independent DSP scenarios: finite/bounded outputs across 44.1/48/96/192 kHz, all four models, generations 0/1/4/12 at aggressive settings; clean and dry impulse identity with nominal delay; increasing HF loss and independent accumulated hiss; nominal-level retention across serial copies; resonant head-bump response; reproducible seed; block-size independence; stepped generation rounding; invalid sample/parameter recovery; nonzero hysteresis loop area. Exact metrics and local CPU timing are saved in dsp-results.txt. Benchmark is a local single-core microbenchmark, not a guarantee of DAW performance or a full UI/audio stress measurement.

Host tests passed state roundtrip, malformed-state rejection, fractional host values on STEP restoration, seven presets, blocks exceeding advertised size, mono/stereo layouts, latency after preparation, and automation IDs. Full output: host-results.txt.

Tracktion pluginval 1.0.4 Windows independently loaded the compiled VST3. Strictness 5 passed; stricter level 10 exposed a JUCE-7 Boolean fractional-value restoration edge case. The project now reports STEP's actual Boolean state canonically, and the regression is covered in HostTests.cpp. Level 10 then passed with seed 63726. Final log: validation/pluginval-windows-level10.txt. Read the log's SUCCESS marker; the validator's process exit status alone is insufficient. Tests cover scan/load, editor while processing, audio, automation, state restoration, parameter thread safety, bus layouts and fuzzing.

The log's initial latency 0 is queried before prepareToPlay. Host tests confirm nonzero reported oversampler + nominal 10 ms latency after preparation. A separate Steinberg VST3 validator was not supplied, and pluginval explicitly skips that subtest. Windows has no AU validation; an auval-labelled log section is not evidence of macOS validation.

## Visual / listening artifacts

Actual native editor snapshots were inspected for all model material differences and lower control labels. A cropped INPUT/OUTPUT label placement was corrected. native-preview.png and native-consumer/archive/dub.png show the compiled UI. Animation is implemented in the editor timer, using host playing/input activity and a reduced-motion preference; no photorealism claim or measured animation/frame-rate specification is made.

Five original synthetic eight-second audio loops were rendered through the actual oversampled plugin at Clean/1/3/7/12 generations. Files are in audio/. Parameters deliberately emphasize coloration to reveal the transfer differences. These are comparison artifacts, not subjective listening approval or recordings of real machines. Demo source is tests/RenderDemo.cpp.

Figma file creation and blank-canvas inspection succeeded, then Starter MCP quota prevented writes. Editable local SVG designs and a syntax-checked manual Figma import plugin are delivered. Cloud design/components and local plugin execution in Figma remain unverified.

## Release work still required

macOS builds/AU validation; real DAW sessions and listening calibration; measured aliasing/null behavior; model/speed transition crossfades; comparison with literal N-generation renders; deeper tape head geometry and wear physics; calibrated VU ballistics; premium photographic materials; signed installers, public name clearance and final release-license review. This is a working GPLv3 development MVP, not a certified commercial release.
