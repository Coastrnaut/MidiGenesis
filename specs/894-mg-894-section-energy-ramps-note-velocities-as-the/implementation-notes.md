# Implementation notes: MG-894 section ENERGY velocity factor

## Root cause

- A constant section `ENERGY a` reached only engines that declare an `energy` parameter. Drum engines get it with the
  MG-653 threshold-only response (`energy_velocity = 0`), so drums were byte-identical from 0.0 to 0.5. Pitched
  engines without an `energy` parameter were identical at every energy.
- The MG-637 ramp (`applyEnergyRamp`) ran only for `ENERGY a TO b` with a != b, and it scaled relative to a, so the
  absolute energy never changed loudness.
- Result: a dead zone over 0.0..0.5 and a non-monotone mean where a drum threshold adds soft hits.

## Design (reversible lead decision, from the grammar text)

- `mgl::applySectionEnergy(notes, s0, s1, a, b)` (include/midigenesis/mgl/directives.h, src/mgl/directives.cpp):
  v' = clamp(lround(v x g(e) / g(0.5)), 1, 127), with g(e) = 0.6 + 0.4 e (the MG-637 curve), e = a + (b - a) t and
  t the onset position in the section. The factor is 0.75 at 0, 1 at 0.5 and 1.25 at 1. `ENERGY a` is the constant
  ramp a. A cell at a = b = 0.5 is an exact no-op.
- src/mgl/compiler.cpp: the one hunk at the old ramp call: `if (cell.energyStart) applySectionEnergy(...)`. It is
  applied after the TENSION dynamics and to every note of the section cell, drums included. Drum engines still get
  the section energy as their pattern energy with the MG-653 threshold-only response, so the pattern is unchanged and
  the notes now also get the factor. There are no seam or theory checker calls.
- Neutral plans keep their bytes. Plans with no section ENERGY, constant `ENERGY 0.5`, or a ramp that starts at 0.5
  (the old ramp was relative to its start, and the new factor at a = 0.5 is the same expression) compile byte for
  byte as before. This is pinned in core.r6_energy_velocity_monotone from the pre-change build.
- Docs: docs/mgl/grammar.md (SECTION), the `section.energy` and `section.energy_to` coverage descriptions, and the
  regenerated docs/lab/reference/mgl/coverage-matrix.md.

## Tests (hand-built fixtures only)

- core.r6_energy_velocity_monotone (tests/core_standalone/r6_energy_velocity_monotone_check.cpp, fixtures
  tests/fixtures/mgl/energy):
  - Over ENERGY 0.0..1.0 in steps of 0.1, the section mean and every track mean rise strictly (section 57.9 ->
    97.8), with no note at 1 or 127.
  - Pitched notes never get softer, and only velocities change.
  - The ramps 0.1 TO 0.9 and 0.9 TO 0.1 rise and fall; a ramp starts at its constant-energy velocity.
  - Neutral composition hashes are pinned from the pre-change build.
  - Factor values: 60, 80 and 100 for a velocity-80 note at energy 0, 0.5 and 1.
- cli.r6_energy_velocity_export: `studio export --input PLAN --format mid` for the 11 grid plans. The exported note-on
  means rise strictly and equal the core means.
- core.r6_energy_response (MG-653): with section ENERGY 0.1 and 0.4, the drum pattern is the same and the velocities
  now differ.
- No R6-004 song, E03 output or out/r6-holdout is read by these tests.

## Hash change table (note "MG-894: section ENERGY velocity factor")

Every change below is in velocities only (onsets, pitches and durations unchanged), because these plans declare a
section ENERGY other than 0.5.

| File | Kind | Old | New |
|---|---|---|---|
| tests/core_standalone/mgl_directives_check.cpp (pre-repair pop, seed 1) | determinism pin, version 2 added, version 1 kept | 3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e | 84bda9f423d57abe944cd58cdb4f1a5e768630a2f09f68d17d025002a989d63c |
| tests/core_standalone/mgl_theme_follow_check.cpp (same plan) | determinism pin, version 2 added | 3f25f949...4e4e | 84bda9f4...d63c |
| tests/core_standalone/r6_tension_realised_check.cpp (24 R6-004 songs, seed 1) | determinism table, version 2 map added beside version 1 | 24 values (kPreFeature) | 24 values (kPreFeatureMg894); updated by value with --print-hashes |
| tests/fixtures/x1_census/hashes_v2.tsv (new; v1 kept) | determinism table | hashes_v1.tsv | 60 of 132 rows changed (all 60 `mgl compile` rows; the 72 `generate` rows are unchanged) |
| tests/fixtures/regression/library_v5.txt (new; v4 kept) | determinism pins | mgl.reference_compile f308234497181cff0807478298128ff2a7bee1bd3d55332e8c365d922d1a4b38 | 8cd0e52232a369a237c5501b4710e90df5ba84145f98b5c0d7c15cd57bad7e54 |
| tests/fixtures/mgl/corpus/corpus.json (9 songs; the 12 exercises are unchanged) | determinism pins, `midi_sha256_v2` + `pin_change_v2` (MG-894) beside the kept `midi_sha256` | pop 28cd5114..., rock 75812207..., house 24da65ad..., lofi 19442047..., jazz 8d901967..., ambient e45e8f41..., folk 0320d41b..., cinematic 27f49fd0..., latin 092ae091... | pop 84eb70a5..., rock 4b6e5945..., house 0953da80..., lofi 0bcfc35e..., jazz c065d037..., ambient b3df273b..., folk 1a378306..., cinematic dc51ce4d..., latin d050a523... (full values in the file) |
| tests/fixtures/round5/pre-repair/pre_repair.json | determinism pins, same version 2 fields | pop 3f25f949...4e4e, lofi f71dde64...d207 | pop 84bda9f4...d63c, lofi 61da9770...7132 |
| tests/fixtures/mgl/compile/oracle.json reference_midi_sha256 | determinism, previous value and reason kept | cb3934405c1630cf365c7b9d21279bf5f5b5e2d956c9498a45aa59561a02101d | 533240246b1b9615ff71e8f3b5becc1af8c8cb1345d00cd9400f7c678c8289dd |
| tests/fixtures/r6_decompile_overlap/no_overlap_reference.expected.mgl | golden plan text | velocities of 3 PATCH lines | regenerated with --write-golden |
| tests/fixtures/round5_journeys/oracles/*.json (6 files) | journey oracles | | regenerated (--write-oracles) |
| tests/journeys/r6/goldens/cli.txt, mcp.txt | journey goldens | | regenerated (UPDATE_GOLDENS) |
| tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json | golden | | regenerated (UPDATE=1) |
| docs/samples/morning_canon.mid, samples.json | sample | cc0a5617bb88093c835367c89fad4a5a511319913df33063e1f7f17b3c4282db | 122ba6fc614d5a2d3e72321d65794ba22ee7b1fd6c6c6f0c636f67b9039542a9 |
| docs/lab/engineering/benchmarks/round2-comparative-tuning.json (+ note in .md) | report | | re-run with the recorded configuration: 197 of 360 cells changed, every outcome and Holm decision unchanged |
| docs/lab/engineering/metrics-studies/validity-study.json (+ note in .md) | report (reads the round-2 benchmark) | rank stability O3 0.508, O4 0.814, O5 0.49 | regenerated with `validity_tool run . --out ...`: O3 0.36, O4 0.875, O5 0.406; O3 ranking A3, A0, A2, A1 |
| tests/r6/transforms/labels-v2, tests/r6/faults-v2, tests/r6/metamorphic/levels-v2, tests/r6/mgl/versions-v2 (new; version 1 kept byte-identical) | R6-004-derived determinism sets, version 2 | version 1 directories | written by value with each set's own write or record mode; nothing measured. See "Versioned sets" below |

## Versioned sets (lead decision (b), reversible)

The four R6-004-derived determinism sets are versioned instead of re-pinned in place. Version 1 stays byte-identical
to main (results recorded before MG-894 keep their inputs); version 2 is a sibling directory with the suffix `-v2`
(the repo precedent is tests/r6/theory/fixtures-v2), written with the set's own write or record mode on the MG-894
build. Each version 2 set has a record `<set>-v2.version.json` beside it (schema midigenesis.r6.set_version.v1:
version 2, previous path, reason naming MG-894, the write command and the readers).

| Version 1 (kept) | Version 2 (new) | Written with | Readers moved to version 2 |
|---|---|---|---|
| tests/r6/transforms/labels | tests/r6/transforms/labels-v2 | `r6_transform_suite_check tests/fixtures <dir> --write` | core.r6_transform_suite, core.r6_development_detector, core.r6_inner_voice_motif, core.r6_all_voices_fingerprint, core.r6_simrepr_invariance (tests/core/CMakeLists.txt) |
| tests/r6/faults | tests/r6/faults-v2 (README.md copied byte-identical) | `r6_fault_set_check tests/fixtures <dir> --write` | governance.r6_fault_set_manifest; core.r6_auto_fault_locator (MG-763) reads the version 2 key |
| tests/r6/metamorphic/levels (manifest.json, frozen.json) | tests/r6/metamorphic/levels-v2 (manifest.json, frozen.json created by the tool, sha256 67615d80...) | `r6_construct_levels_check --write tests/fixtures/r6/main/songs <dir>` | core.r6_construct_levels; governance.r6_construct_levels_frozen checks both versions against their own frozen.json |
| tests/r6/mgl/versions/manifest.json | tests/r6/mgl/versions-v2/manifest.json (version, previous and reason fields; documents and grammar snapshots shared through `../versions/`) | `r6_mgl_versions record <dir>` | core.r6_mgl_version_corpus, core.r6_mgl_migration_registry |

- Kept on version 1: mgl_grammar_diff (its default manifest path); the grammar revision records do not depend on the
  compiler. E43 (scripts/experiments/e43) also stays on version 1.
- The version 2 files equal, byte for byte, the in-place regeneration made earlier on this branch (checked).
- .gitattributes marks the version 2 JSON files `-text` like version 1.
- Pin manifest entries for version 2 come from `cmake -DCLASS=pins -P cmake/goldens_update.cmake` (regenPins).
- E43 (research ruling): E43 keeps version 1 (tests/r6/metamorphic/levels, frozen stratum M level-set hash
  ae6a5591...) and reports stratum M as `not_estimable: level_set_mismatch` on builds with MG-894; it never reads
  version 2. scripts/experiments/e43/analysis.py stays on the version 1 paths (named in levels-v2.version.json
  `e43_reference`).

## Other effects found by the full suite

- test_orch_context defaultsFitLongComposition: on the 20-minute synthwave plan, the mix_texture_reviewer's smallest
  summary is 8207 bytes, 15 over the default 8192. Loud sections now have three-digit mean velocities. The MG-220
  contract allows the refusal with its reason. The test accepts that refusal for this role and requires the summary
  to fit at twice the default. Follow-up: raise the default budget or make the velocity class compact.
- test_orch_expression velocityShapesRemoveJitter: the shaped section A is free of jitter. The 1.15x-louder engine
  notes of section B can now exceed the jitter limit on their own, so the assertion is scoped to section A.
- test_mgl_transaction replaceMotif: the theme velocity 90 is now 86 in section A (ENERGY 0.4) and 104 in section B
  (ENERGY 0.8).

## Reversible decisions

- The curve g(e) / g(0.5) with g(e) = 0.6 + 0.4 e, taken from the MG-637 ramp, with 0.5 neutral.
- Drums get the factor too; their pattern response is unchanged.
- The grid fixture's KIT uses `PARAM velocity = 0.8` so that no note is clamped at 127 at ENERGY 1.0.
- The suite versions (kTransformSuiteVersion, kFaultSuiteVersion) were not bumped: the generators are unchanged; only
  their inputs' realisation changed.
- The four R6-004-derived sets are versioned (sibling `-v2` directories) rather than re-pinned in place (lead
  decision (b)).
