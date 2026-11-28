# REPRINT 0.2 - new features

This development update keeps the original VST3/AU plugin identity and existing parameter IDs. It replaces the earlier REPRINT bundle when installed. Keep a backup of important sessions and rendered audio before upgrading. The 0.1.1 installer and Shopify release remain available separately.

## Generation history and the copy chain

The CLEAN / 1-12 strip auditions virtual copy counts using the current controls. It is a comparison strip, not a recording of earlier audio or an undo history. Continuous GENERATION values remain available from the main knob; STEP chooses whole copies. Set a machine for each of the twelve copies. Main model inherits the selector at the top. Future copies are dimmed until they contribute. Each selection is an automatable parameter and saves with the project. For generations above four, four bounded DSP cells represent grouped transfers; models within each group are averaged. It is an efficient approximation, not twelve complete machine emulations.

## Wear and tape detail

Wear Pattern chooses stochastic oxide loss, periodic dropouts, asymmetric edge damage or tape chew. WEAR and TAPE AGE set severity. These are original creative patterns, not measured damaged-tape models. NOISE remains the hiss control; HUM adds mains-like 50/60 Hz contamination. STEREO DRIFT scales slow, independent timing wander; it does not remove all other stereo differences. TRANSIENT SOFT adds progressive smoothing. HF LOSS darkens the recording independently of age and tape speed.

## Auto level

AUTO LEVEL compares running RMS energy of the wet path and latency-aligned input. It adapts slowly and limits correction to +/-12 dB. Quiet input and tape ramps do not update the correction target. It is not LUFS matching, clipping protection or a limiter. Use OUTPUT to finish matching by ear. AUTO LEVEL defaults off, including factory presets, to preserve earlier behavior. MIX still blends the dry and processed paths.

## Transport effects

RUN TAPE starts or brakes the wet path. BRAKE and STARTUP set the ramp times (0.05-4 seconds). TAPE RATE sets the running rate (0.25x-2x) and changes pitch through a bounded two-head granular delay. It is a creative transport approximation, not a full stopped tape simulation. SPEED (7.5/15/30 IPS) remains the tone/machine setting. Stopping at MIX below 1 retains dry audio. Transport effects intentionally change timing; use full wet when evaluating the effect. Host automation can control all transport parameters. STILL only freezes the animation.

## Reprint to WAV

Click REPRINT TO WAV, choose a mono/stereo WAV or AIFF source, and choose a new WAV filename. Rendering runs in the background with a snapshot of the current audio controls, a fresh processing engine, the source sample rate/channel count and 24-bit PCM output. Nominal plugin latency is trimmed; the file duration matches the source. Transport modulation can intentionally move material beyond that nominal boundary. There is no additional reverb-style tail. Existing files and the source are never overwritten. CANCEL discards the unfinished print. Closing the editor cancels an active render. Use shorter files if you need an immediate print.

Import the resulting file into your DAW to commit a copy or reprint it again. REPRINT does not replace your DAW's media automatically. This is offline file rendering, not live capture of a DAW bus. Rendered audio uses the selected settings, not the DAW's automation timeline. Load a processed result and select one generation to add one more transfer; choosing twelve again adds another twelve-copy approximation.

## Resize, compact and presets

Drag the editor corner to scale the front panel. COMPACT removes the large reel display but keeps the sound controls, history, chain and render tools. COMPACT and STILL save in project state; they do not change sound. The original seven presets retain their positions; eight more cover drum bus warmth, vocal velvet, bass print, sample patina, mix master, broken archive, gentle movement and dub texture. Loading a preset resets advanced parameters, chain overrides and transport settings as well as the original controls.

## Installation

Close the DAW before installing. On Windows, select VST3 and Install for all users to install REPRINT.vst3 in C:\Program Files\Common Files\VST3. The corrected administrator handoff continues automatically after approval. Rescan the host. Per-user installation remains an option and uses %LOCALAPPDATA%\Programs\Common\VST3. The Windows installer is unsigned.

macOS currently has a native-build handoff package, not a verified precompiled release. It requires macOS 11+, CMake 3.22+ and Xcode Command Line Tools. Run the included Mac launcher to compile universal arm64/x86_64 VST3, AU and standalone binaries, run the tests and make a local .pkg. After installing the package on the Mac, run the included AU validation command. Developer ID signing and notarization require the publisher's Apple credentials; none are included.

## License

GPL-3.0-only. The magnetic core retains CHOW Tape Model attribution; the new controls, transfer grouping, transport approximation, render workflow and interface are original additions. Corresponding source, JUCE sources and notices are included with installers. Models and wear patterns are creative approximations, not endorsements or exact hardware emulations.
