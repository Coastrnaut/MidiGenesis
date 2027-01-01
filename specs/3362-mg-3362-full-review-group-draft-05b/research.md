# Research: MG-3362

## R1. Where the sweep lives
- Decision: the orchestration module (mg_core), beside the other offline harnesses.
- Rationale: it calls ai (plan), generators (compose) and analysis (spearman), and all three are mg_core modules.
- Alternatives: analysis, which would then depend on ai and generators. Rejected.

## R2. Target observable
- Decision (research, 2026-12-25): notes per bar, with a positive sign, for both shipped controls. Loudness is reported beside it.
- Rationale: a person who raises Complexity expects a busier song. Mean velocity would also call a song that only gets louder
  responsive, and it changes when a quiet part enters.
- Alternatives: mean note velocity (the reading of 2026-12-22), replaced. A registered metric needs a research or owner ruling
  under decision 325.

## R3. Seeds and presets
- Decision: seeds 20261203..20261210, and the presets techno, synthwave and jazz (three different style families from
  genrePresets()).
- Rationale: the project's seed base (level_summary.h kSeeds). Fixed lists keep the report byte-identical.

## R4. Shuffled-setting fixture
- Decision: a fixed derangement (setting i against the song of setting (i + 2) mod 5) applied when scoring, not a random shuffle.
- Rationale: deterministic, and for a monotone response it gives rho = -0.5 on 5 points (d squared sums to 30), well below 0.8.

## R5. Risk: clamping
- Complexity is clamped to 0..1 after the shift, so loud sections saturate at 0.75 and 1. The ties lower rho but keep it
  monotone. Section energy may move loudness more than the number of notes in some presets. A verdict other than `responsive` is a
  finding: it goes to research with the report. The design, the presets and the 0.8 are not changed to improve it.
