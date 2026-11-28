# REPRINT 0.2.0 validation

Windows x64 VST3 and standalone compiled with MSVC. Four CTest suites passed:

- DSP: 75 scenarios, including supported sample rates, all machine models, generation accumulation, clean/dry identity, deterministic seeds, host block independence and invalid inputs.
- NewFeatures: per-copy isolation/inheritance, actual coloration changes, HF loss, transient softness, hum frequency separation, four wear styles, RMS matching, stopped silence, restart, 2x pitch behavior and 24 stress combinations.
- HostIntegration: state, malformed state, all presets, oversized blocks, mono/stereo layouts, latency and parameter exposure.
- NewWorkflows: legacy defaults, new parameter/compact recall, all thirteen generation choices, all fifteen presets, resizable compact editor, offline 24-bit WAV length/rate/channels/level, source preservation, existing-output protection and cancellation.

pluginval strictness 10 passed with GUI tests and parameter fuzzing (Windows). The log is shipped with the development release. Native full/compact editor snapshots were rendered and visually checked. The grouped 12-generation stereo engine at a 96 kHz engine rate measured about 0.08 seconds of processing per second of audio on this machine; this is a local microbenchmark, not a real-world DAW CPU guarantee.

The Windows compiler's debug-PDB helper was mismatched after a system toolchain update. The local build used embedded CodeView (/Z7) for helper tools. JUCE source itself was not changed. This is a local build workaround, not a plugin runtime dependency.

On 2026-11-28, [GitHub Actions run 46182562154](https://github.com/avemcree-byte/REPRINT/actions/runs/46182562154), commit ea0968169088e3f48973e2d339db4ed9ab2c038a, passed Windows, native Apple Silicon (macos-15) and native Intel (macos-15-intel) jobs. Each Mac built universal arm64/x86_64 VST3, AU and standalone binaries; passed all four CTest suites; verified both binary architectures and ad-hoc code signatures; produced a native .pkg; installed it successfully; verified the system VST3/AU destinations; and passed `auval -v aufx GnLs MgMm`. Development artifacts include the installer, complete corresponding source, guide and logs.

The native build exposed and fixed JUCE 7's removed macOS screen-capture API, lipo argument order, Bash 3.2 unsigned-package handling, installer bundle relocation and AU registration refresh. The documented JUCE compatibility patch retains its upstream notices. Installer component relocation is disabled so a developer build folder cannot divert the installed plugins.

Developer ID signing, notarization, uninstall verification, a separate macOS VST3 validator and personal Mac/DAW listening tests remain pending. Ad-hoc signature verification is not Apple publisher signing or notarization. Earlier validation documents describe the original Windows-only milestone; this report supersedes their pending Mac status.

Listening tests in representative DAWs and on varied audio remain useful before replacing a public release. Generation grouping, two-head pitch/transport and RMS matching are documented creative approximations. No exact hardware or standards loudness-normalization claim is made.
