# REPRINT 0.2.0 validation

Windows x64 VST3 and standalone compiled with MSVC. Four CTest suites passed:

- DSP: 75 scenarios, including supported sample rates, all machine models, generation accumulation, clean/dry identity, deterministic seeds, host block independence and invalid inputs.
- NewFeatures: per-copy isolation/inheritance, actual coloration changes, HF loss, transient softness, hum frequency separation, four wear styles, RMS matching, stopped silence, restart, 2x pitch behavior and 24 stress combinations.
- HostIntegration: state, malformed state, all presets, oversized blocks, mono/stereo layouts, latency and parameter exposure.
- NewWorkflows: legacy defaults, new parameter/compact recall, all thirteen generation choices, all fifteen presets, resizable compact editor, offline 24-bit WAV length/rate/channels/level, source preservation, existing-output protection and cancellation.

pluginval strictness 10 passed with GUI tests and parameter fuzzing (Windows). The log is shipped with the development release. Native full/compact editor snapshots were rendered and visually checked. The grouped 12-generation stereo engine at a 96 kHz engine rate measured about 0.08 seconds of processing per second of audio on this machine; this is a local microbenchmark, not a real-world DAW CPU guarantee.

The Windows compiler's debug-PDB helper was mismatched after a system toolchain update. The local build used embedded CodeView (/Z7) for helper tools. JUCE source itself was not changed. This is a local build workaround, not a plugin runtime dependency.

macOS binaries, AU validation, install/uninstall, signing and notarization have not been executed in this Windows workspace. The Mac build launcher now sets Release explicitly (the former single-config path could disagree with the expected Release artifact folder), checks both Mach-O architectures, verifies code signatures and creates a fresh installer staging folder. Run on the available Mac, then return build.log and the installed-AU validation report. A Mac package must not be called tested or precompiled until that run succeeds.

Listening tests in representative DAWs and on varied audio remain useful before replacing a public release. Generation grouping, two-head pitch/transport and RMS matching are documented creative approximations. No exact hardware or standards loudness-normalization claim is made.
