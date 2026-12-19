# Research: MG-3743

## R1 Preset parameters (general genre traits only)

- Decision: `industrial_metal` (family electronic): 100-150 BPM (128), E phrygian, modal grammar, 4 bars per chord,
  form `intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,breakdown:8,chorus3:16,outro:8`, straight groove,
  machine-tight humanization; roles Drums `drums_four_on_floor`, Percussion `euclid_drum_layers` from energy 0.3 (the
  metallic machine layer), Bass `bass_pedal` (synth_bass), Guitar `comp_ostinato` (distortion_guitar), Lead
  `motif_repetition` (synth_lead) from energy 0.6.
  `metal` (family popular): 100-180 BPM (150), E minor, modal grammar, 2 bars per chord, form
  `intro:8,riff:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8`, straight groove; roles Drums
  `drums_rock`, Bass `bass_root_fifth` (picked_bass), Guitar `comp_ostinato` (distortion_guitar), Lead
  `additive_meter_riff` (overdriven_guitar) from energy 0.3.
- Rationale: these are widely taught traits (mechanical drum-machine pulse and a static low pedal for industrial; fast
  straight drums, low-register minor riffs, distorted guitars and a solo for metal). Only registered engines and
  catalogued instruments; `distortion_guitar` (GM 30), `overdriven_guitar` (29) and `picked_bass` (34) are MG-3712
  catalogue entries that `findInstrument` resolves. Source label "general practice convention" as for the other
  non-cited presets; no register id is claimed.
- Alternatives: an id `industrial` (rejected: it is the MG-3636 analysis profile name and would shadow it in
  `weightProfileFor`); calibrated bands (rejected: an MG-635 deliverable, would need a calibration run and claims).

## R2 Unmatched genre words

- Decision: a fixed list in preset_alias.cpp: punk, grunge, emo, shoegaze, ska -> rock; hardcore, grindcore -> metal;
  ebm, goth -> industrial_metal; disco -> house; gospel -> rnb; afrobeat -> funk; salsa -> latin_jazz; reggae, dub ->
  downtempo; and the documented ambiguous words electronic -> techno, house, synthwave; edm -> house,
  progressive_trance; folk -> folk_waltz, celtic_jig, singer_songwriter; latin -> latin_jazz, bossa_nova; chill ->
  downtempo, lofi_hiphop; prog -> progressive_rock, progressive_trance; rap -> boom_bap, trap.
- Rationale: deterministic, documented, no false positives on ordinary words; suggestions only point at catalogued
  presets (checked by the test).
- Alternatives: edit-distance "did you mean" over all words (rejected: flags ordinary words and typos unpredictably).
