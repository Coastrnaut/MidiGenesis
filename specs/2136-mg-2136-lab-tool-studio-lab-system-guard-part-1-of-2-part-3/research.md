# Research: MG-2136

- **D1 Validator**: `checkPlan(text, base)` (MG-831 shared validation; MG-1258 engine stage over the same base). The lock
  refusals live in the compile over a base (`mgl.compile.locked_section|locked_track|locked_chord`).
- **D2 Independent check**: never reads the validator's diagnostics. Rule: `loadPlanSource` fails or `validateSemantics`
  reports an error. Lock: a strict compile without base (seed 1, engine fallback off) compared with the base's locked
  section (label, start bar, bars), locked track / locked-note track names and locked chords (start, duration, symbol).
  A plan whose no-base compile fails is a rule break. Alternative rejected: re-running the compile over the base (the
  same code path as the validator, so not independent).
- **D3 Generated plans**: `runGrammarFuzz` with valid cases only, k = 1, stability off, maxCases 60; its case texts are
  standalone plans, so against the base most must be refused for missing locked tracks: that is the path the planted
  fault opens.
- **D4 Mutations**: 8 kinds on the base plan lines (resize_section, rename_section, drop_section, swap_sections,
  drop_track, change_chord, change_engine, add_track) plus identity; seeded SplitMix64; 240 plans.
- **D5 Planted fault**: a validator wrapper that calls `checkPlan(text, nullptr)` for generated plans; the campaign must
  report findings and every finding must be a generated plan.
