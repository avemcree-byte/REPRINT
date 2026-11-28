# Host parameter map, schema 1

| ID | Range | Default | Meaning |
|---|---|---|---|
| generation | 0–12, 0.01 | 1 | Clean through 12 copies; grouped architecture after 4 |
| stepped | bool | false | Round target to whole copies |
| drive | −12–24 dB | 3 | Record level into magnetic cells |
| bias | 0–1 | .5 | Reversible magnetisation mapping; no exact AC bias calibration |
| age | 0–1 | .15 | Tape loss, noise, magnetic softness and drift |
| speed | 7.5 / 15 / 30 IPS | 15 | Bandwidth, bass contour and displayed transport speed |
| wow | 0–1 | .1 | Slow speed fluctuation / random variance |
| flutter | 0–1 | .08 | Faster speed fluctuation |
| wear | 0–1 | .08 | Smoothed stochastic dropouts / oxide degradation |
| noise | 0–1 | .12 | Independent per-transfer hiss level |
| bump | 0–1 | .2 | Resonant low-frequency head contour, approximated by a peaking biquad |
| width | 0–2 | 1 | Mid/side output spread; 0 mono |
| mix | 0–1 | 1 | Nominal-delay-aligned linear wet/dry |
| input | −24–24 dB | 0 | Input gain before both paths |
| output | −24–12 dB | 0 | Gain after mix |
| model | Studio / Consumer / Archive / Dub | Studio | Original DSP profile and reel skin |

All 16 parameters are host-visible and automatable. 13 continuous controls have editable numeric values, arrow-key control, double-click defaults and tooltips. Presets are host programs and a GUI menu; presets replace all audio controls, not reduced-motion preference. The editor's STILL setting is saved with state but is not an audio parameter. Head bump is a resonant contour approximation, not a head-geometry physical model; emphasis/deemphasis is always on inside transfer cells, with no separate host controls in this MVP.
