# Research: MG-635 Genre presets

All sources were verified on 2026-12-03 by one read-only page fetch each; locators are recorded in
docs/research/sources.json and docs/round5/research/genre-presets.md.

## Decision 1: Sources per preset

| Preset | Sources | Conventions taken |
|---|---|---|
| pop | S1257 (de Clercq 2017, MTO 23.3, sections 1.2, 1.7, 2.3, 2.4, 2.6), S1258 (de Clercq & Temperley 2011, abstract) | verse, prechorus, chorus, bridge; chorus thicker and higher; IV most common after I |
| rock | S1258, S1121 (Temperley & de Clercq 2013), S1120 (Temperley 2007, abstract), S1257 | IV before the tonic; melody may separate from harmony in verses; verse-chorus form |
| lofi_hiphop | S1250 (Neal 2022, Organised Sound 27(1): Introduction; 3.1), S1251 (Winston & Saywood 2019, abstract), S1252 (Frane 2017, abstract), S1253 (Danielsen et al. 2023, "The elastic feel of hip-hop") | tempo 60-80 BPM, sparse beats, dry close drums; subtle 16th swing (median about 1.2:1); flexible, off-grid placement |
| rnb | S1256 (Hudson 2023, Current Musicology 109/110, abstract), S1253 | short fixed harmonic loops with extended chords, bass below the chord root; elastic, laid-back timing |
| trap | S1254 (Hein 2016, NYU MusEDLab), S1255 (Duinker 2019, Popular Music 38(3), abstract), S1253 | about 70 BPM felt, programmed at 140 with the snare on beat three; 32nd and triplet hi-hats; no swing (syncopation instead); sparse slow beats; triplet rhythms; close-to-quantized timing |

Rationale: these were the only primary or authoritative items found that state conventions for these genres; a
search for peer-reviewed trap beat analysis found none beyond Duinker's flow study, so the university lab page S1254
supplies the beat conventions with its limits recorded. Alternatives: production-blog guides (rejected: not
authoritative), encyclopedia pages (rejected: secondary).

## Decision 2: Swing mapping

The `swing_16th` groove delays the even 16th by (1/3) * amount of a 16th step. A long:short ratio of 1.2:1 needs a
delay of 0.0909 step, so amount 0.25 (delay 0.0833 step, ratio 1.18:1) is the nearest quarter step. Lofi uses
`swing_16th@0.25`; trap uses `straight` (S1254: no swing; S1253: close to quantized); R&B uses `laid_back@0.25`
(S1253 elastic timing).

## Decision 3: Bands

Fitted on the preset's own compose output, seeds 1..8, default request: [min - 0.05, max + 0.05] clamped to 0..1,
two decimals; the basis text names the seeds and any source. Metrics chosen are ones the weight profile uses and
that are known for every preset song (no unknown values). Alternative: corpus calibration (rejected: no corpus, no
copied music).

## Decision 4: Engines

Only registered engines; cross-role uses limited to ones already present in the catalogue
(`gv_laid_back_bass as bass`, `comp_ostinato as guitar`) so the integration report's cross-role list is unchanged.

## Decision 5: Distinctness

Each new profile has a unique form signature and a unique groove/grammar/key combination; the existing
`test_genre_profiles` distinctness test proves >= 4 of 12 fields against every other profile.
