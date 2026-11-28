# REPRINT

Free, open-source reel-to-reel tape coloration and generation-loss effect.

![REPRINT 0.2.0 interface](design/native-v020.png)

**License: GPL-3.0-only. Version: 0.2.0.**

[Free plugin download](https://6teenlevels.com/products/reprint-tape-generation-loss-plugin) | [User guide](docs/REPRINT-0.2-User-Guide.pdf) | [Licensing and attribution](NOTICE)

## Features

GPLv3 development update with the CHOW-derived magnetic core and original product interface. Includes:

- CLEAN / 1-12 generation audition strip and twelve per-copy machine choices.
- Four wear patterns: oxide loss, periodic dropout, edge damage and tape chew.
- Optional adaptive RMS level matching, separate hum (50/60 Hz), stereo drift, transient softness and HF loss.
- Automatable tape stop/start, brake/startup timing and 0.25x-2x pitch-changing tape rate.
- Background REPRINT TO WAV rendering with cancellation, latency trim and source preservation.
- Resizable full/compact interface and fifteen presets.

Read [the user guide](docs/USER-GUIDE-0.2.md) for workflows and approximation limits. Existing plugin identity and original parameter IDs remain stable. New controls use AU version hint 2; old controls retain version hint 1. Legacy states fill missing controls with neutral defaults.

## Build

CMake 3.22+, C++17 and the platform compiler. JUCE 7.0.12 is pinned at 4f43011b96eb0636104cb3e433894cda98243626. The full corresponding-source ZIP in `source-distribution/` includes vendor/JUCE for offline builds. Extract that ZIP separately to build without fetching dependencies.

Configure with `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, build with `cmake --build build --config Release --parallel 3`, then `ctest --test-dir build -C Release --output-on-failure`.

Windows builds VST3 and standalone. macOS adds AU. Run `installer/macos/build-macos.sh` on a Mac for universal binaries and a native .pkg. It verifies both Mach-O architectures and code signatures and runs the native DSP/host/workflow tests. After installation, use `auval -v aufx GnLs MgMm` for AU validation.

[GitHub Actions](https://github.com/avemcree-byte/REPRINT/actions/workflows/build.yml) builds and tests Windows plus native Apple Silicon and Intel Macs on pushes, pull requests and manual dispatch. [Run 46182562154](https://github.com/avemcree-byte/REPRINT/actions/runs/46182562154) passed all three jobs, including installation and AU validation on both Macs. Download a Mac development artifact from that run for the universal installer, source, guide and logs. See [validation details](docs/VALIDATION-0.2.md).

The four generation cells remain bounded in cost. Above four copies, each cell represents a group and averages the selected machine profiles in that group. History buttons audition a generation count; they do not store prior audio. Transport uses two moving delay heads, not a physical tape loop. Auto level is limited RMS matching rather than loudness normalization.

License: GPL-3.0-only; see LICENSE, NOTICE and licenses/. Do not distribute without corresponding source and retained third-party notices. Installers are development builds and are not publisher-signed or notarized. Windows installation and checkout delivery have been confirmed by the project owner. Mac installation and AU validation passed on GitHub's native runners; personal Mac/DAW listening tests remain pending.

## Repository layout

- `Source/`: JUCE processor/editor and the bounded tape engine.
- `tests/`: DSP, parameter/state, rendering and host workflow tests.
- `installer/`: Windows setup and macOS build/package scripts.
- `docs/`: user guide, architecture, validation notes and upstream review.
- `licenses/`, `LICENSE`, `NOTICE`: required licensing and attribution.
- `source-distribution/`: the exact full corresponding source for the distributed 0.2.0 build, including JUCE.

The `GenLoss` internal target and parameter-state names are retained for compatibility; the product is REPRINT. Generic builds fetch the exact pinned JUCE commit. To build an installer, use a local JUCE source checkout or extract the full corresponding-source archive and pass its vendor/JUCE directory. All shell launchers are executable in this repository.

## Contributing

Bug reports and pull requests are welcome. Please describe the host, operating system, plugin version, reproduction steps and expected behavior. Build and run the four test suites before submitting DSP or workflow changes. Contributions must be compatible with GPL-3.0-only and preserve existing notices and parameter IDs.

## Attribution

The magnetic hysteresis core is derived from CHOW Tape Model by Jatin Chowdhury and contributors. REPRINT uses an original interface and creative machine profiles; no CHOW branding or UI is copied. See NOTICE for exact upstream revisions, changed-file attribution and JUCE/VST3 licensing. This repository does not claim exact named-hardware emulation.
