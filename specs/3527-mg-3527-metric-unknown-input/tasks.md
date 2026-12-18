# Tasks: MG-3527 metrics say unknown for a missing input

**Input**: spec.md, plan.md, research.md (R1-R6), data-model.md, contracts/metric-unknown.md, quickstart.md
**Tests**: requested by the spec (SC-001..SC-004) and the lead (the chart byte baseline first).

Stop rule (lead, 2026-12-18): if the recorded chart scorer bytes do not match after an engine change, stop and report
to the lead. Never re-record the baseline after T002.

## Phase 1: Setup

- [x] T001 Build the base revision in slot-4 (agent-ninja-release through the build token) and copy the
  midigenesis_studio_core and midigenesis binaries out to the slot4-tw scratch folder for the recording.

## Phase 2: Foundational (the chart byte baseline, before any engine edit)

- [x] T002 Write tests/cli/chart_bytes_mg3527.cmake: it runs `studio chart analyze --json`,
  `studio chart headroom --json` and `suggest --json` (with `--reference-midi` from `midi-export`) on
  tests/fixtures/chart/funk-002.mgchart, industrial-035.mgchart, identity/parent.mgchart and the planted charts of
  T003, and compares every output byte for byte with tests/cli/expected/chart_bytes_mg3527/. `-DRECORD=ON` writes the
  expected files instead.
- [x] T003 [P] Write the planted charts in tests/fixtures/chart/unknown/: stepwise lead (no leap over 4 semitones),
  one pitched track, unison only (no two different pitches together), and every onset off the beat (the dialects nudge
  timing, so an all-on-beat chart cannot be written).
- [x] T004 Record the baseline with the T001 binaries at the base revision, register cli.chart_bytes_mg3527 in
  tests/cli/CMakeLists.txt, and commit the recording before T006.

## Lead ruling on analyze finding C1 (2026-12-18): option A, bump to mg.metrics.v2

The frozen metric baseline tests/fixtures/metrics/baseline_v1.txt prints the unknown flag of the 39 baseline metrics
on 7 reference fixtures, and `metric_tool freeze` refuses to overwrite it ("baseline changes require a schema bump").
This feature flips 8 of its lines. Lead conditions:
1. First check that the variant ranking inputsHash does not reach Music's lane. Done: in the repository only the
   GUI variant ranking panel reads it (src/gui/variant_ranking_panel.cpp); scripts/experiments, src/cli (studio, morph,
   chart paths) never read the hash or the schema string; a read-only search of the private temp folder found it only
   in source copies, ledgers and test logs, in no Music record.
2. baseline_v2.txt is frozen on Windows only. The glibc-2.39, glibc-2.43 and macOS 27 pin sets get their v2 files
   recorded on those runtimes, never derived (pending, below).
3. baseline_v1.txt and its oracle stay intact: `metric_tool check` verifies that the v1 record differs from the current
   snapshot only by the 8 declared flips (on every runtime, against that runtime's own v1 record).

### Pending runtime-pin records (recorded on their own runtime, never derived)

- tests/fixtures/runtime-pins/glibc-2.39/metrics/baseline_v2.txt
- tests/fixtures/runtime-pins/glibc-2.43/metrics/baseline_v2.txt
- tests/fixtures/runtime-pins/libsystem_m-macos-27/metrics/baseline_v2.txt

Until each exists, on that runtime: core.metric_baseline runs the v1 migration check and the docs check, then exits 77
(ctest: skipped, "PENDING"); the registry unit test skips its snapshot comparison; core.r7_stats_runtime_pins prints
"metrics/baseline_v2.txt pending" for the set and still compares its v1 file with the Windows v1 file.

- [x] T017 Record each pending pin-set baseline_v2.txt on its runtime (`metric_tool freeze`), outside this feature's
  gate if needed. Deferred 2026-12-18 by amendments/001.md to a follow-up id (the three files are recorded on their own
  runtimes; until then core.metric_baseline skips there as PENDING).

## Phase 3: User Story 1 - A missing input reads as unknown (P1)

Independent test: core.metric_unknown_inputs passes; cli.chart_bytes_mg3527 still matches.

- [x] T005 [P] [US1] Write tests/core_standalone/metric_unknown_inputs_check.cpp: one planted song per metric; each
  is unknown with the fixed reason, the stored value is the legacy value, and a measured song is unchanged.
- [x] T006 [US1] In src/analysis/analysis.cpp, turn the four fallbacks into unknown with the stored legacy value and
  the fixed reasons: harmony.dissonance_rate 0.0 "no two different pitches sound together"; melody.leap_recovery 1.0
  "no leaps larger than a major third"; rhythm.accent_alignment 0.5 "onsets only on or only off beats";
  arrangement.role_separation 1.0 "fewer than two pitched tracks with notes".
- [x] T007 [US1] Add the unknown rule to the four definitions in src/analysis/metric_registry.cpp.
- [x] T008 [US1] Build; run core.metric_unknown_inputs and cli.chart_bytes_mg3527. On a chart byte mismatch, stop
  and report to the lead.

## Phase 4: User Story 2 - A combined score says what it left out (P1)

Independent test: the composite cases of metric_unknown_inputs pass; the migration test lists old and new values.

- [x] T009 [US2] Extend metric_unknown_inputs_check.cpp: a planted song with two unknown weighted metrics lists both
  ids in `excluded` and renormalises; an all-unknown composite keeps coverage 0 and value unknown.
- [x] T010 [US2] Migration test: the old and new composite value per weight profile on the planted songs, side by
  side, in tests/core_standalone/metric_unknown_inputs_check.cpp; update any moved golden with its reason listed
  below.
- [x] T011 [P] [US2] Add DiversityConfig.descriptorRule ("v1" default, "v2") in
  include/midigenesis/evolution/diversity_search.h and src/evolution/diversity_search.cpp; v2 leaves unknown axes out
  of novelty, uses an unknown bin, and records descriptor_rule and unknown_axes.
- [x] T012 [US2] Write tests/core_standalone/diversity_descriptor_rule_check.cpp: v1 output byte-identical to
  before; v2 differs only where an axis is unknown.

## Phase 5: User Story 3 - Silent caps are stated (P2)

- [x] T013 [P] [US3] Add the "(first N of M <unit>)" suffix at each cap: metric_form.cpp, metric_literature.cpp,
  metric_rhythm.cpp (256 bars), metric_interval.cpp (4096 intervals), analysis.cpp polyphony (4096 samples),
  metric_texture.cpp (65536 beats). Values unchanged.
- [x] T014 [US3] Extend metric_unknown_inputs_check.cpp with one over-cap song per cap (value equal to before, suffix
  present).

## Phase 6: Polish

- [x] T015 Run the metric, chart, evaluation, MCP and evolution suites and `ctest --preset agent-ninja-product`;
  list every golden that moved, with its reason, below.
- [x] T016 Converge: every FR and SC has a task and a passing test.

## Baseline record (T004)

Recorded at ff7f8a6d9 (base 1fbff75a1 plus spec commits only; no engine edit) with binaries copied out of the slot
build: 24 outputs (8 charts x analyze, headroom, suggest). Replayed twice, byte-identical. suggest's
`elapsed_seconds` (wall time) is the one masked field. industrial-035's suggest is recorded as its refusal (exit 5,
the reference hard gate's range check on the metal-hits lane); its analyze and headroom outputs are full reports.

## Stop (T008, 2026-12-18): cli.chart_bytes_mg3527 mismatch, reported to the lead

- All 8 `studio chart analyze` and all 8 `studio chart headroom` outputs are byte-identical after the engine change.
- All 7 recorded `suggest` reports differ:
  - every suggest report embeds the reader executable's sha256 (`reader.executable_sha256`,
    `fixed_timing.proof.inputs.reader_sha256` and so `proof_sha256`), which changes with any rebuild: a harness flaw,
    not a product change;
  - the `midi` block (the MIDI scorer over the exported reference MIDI) now reports the four metrics as unknown on the
    planted charts: known_count, coverage, ceilings and blocked_if_held_alone move;
  - on funk-002 (a real dev fixture), the role_separation question's per-bar slice deviations move (-0.4930555 to
    -0.4861111, chart and midi), because single-bar slices with one pitched track are now unknown instead of 1.0.
- Work stopped here; no golden re-recorded.

## Lead ruling on the T008 stop (2026-12-18): option (a)

The chart scorer, suggest's MIDI scorer and its slices (metric localization), the chart identity check and the
`analyze` CLI (a Music-lane reader: accept.py's ruling-134 known set and composite) read the four metrics as v1 did,
through `computeMetricsLegacyV1`. The byte test masks only the three executable hashes, each named with its reason, on
both sides at compare time; the recording is not re-taken. Option (b), these readers honouring the flag, is an owner
follow-up candidate in spec.md.

- [x] T008a [US1] Add `computeMetricsLegacyV1` (include/midigenesis/analysis/analysis.h, src/analysis/analysis.cpp)
  and use it in src/analysis/chart_analysis.cpp, src/cli/suggest.cpp, src/analysis/localization.cpp,
  src/mgl/chart_identity.cpp and the `analyze` command in src/cli/main.cpp; a legacy-reader case in
  metric_unknown_inputs_check.cpp.
- [x] T008b Mask reader.executable_sha256, fixed_timing.proof.inputs.reader_sha256 and proof_sha256 in
  tests/cli/chart_bytes_mg3527.cmake; cli.chart_bytes_mg3527 passes against the base recording (every other byte,
  including funk-002's role_separation deviations and the planted `midi` blocks).

## Suite results (T015, 2026-12-18)

- Metric, chart, suggest, diversity, evolution, evaluation, MCP, localization, identity, analyze, regression,
  validity, catalog and honesty suites: 271 of 271 passed (after the option (a) change).
- `ctest --preset agent-ninja-product`: 2373 of 2377 passed. The failures were core.regression_library and
  core.regression_selftest (fixed by library_v6), cli.r6_studio_analyze_seeds (fixed by making `analyze` a legacy
  reader) and daw.reaper_schema2_exact (passed on rerun, unrelated to this change). All four pass now.

## Moved goldens

Each is an explicit version change or a regenerated view of the v2 registry; no hash was edited by hand.

- tests/fixtures/metrics/baseline_v2.txt (new; baseline_v1.txt unchanged): the header plus 8 lines flip `unknown=0`
  to `unknown=1` (single_note: dissonance, role_separation; drums_only: accent; c_major_song: accent;
  dissonant_cluster: leap, accent, role_separation; syncopated_expressive: role_separation). Values unchanged.
  Migration checked by metric_tool `check`.
- tests/fixtures/regression/library_v6.txt (new; v1..v5 unchanged, repinned with `regression_tool repin`): 5 pins of
  harmony.dissonance_rate move `u=0` to `u=1` (timing.quantized, timing.ragged, exception.straight_eighths,
  exception.swung_declared, exception.swung_undeclared): no two different pitches sound together. Values unchanged.
- tests/regression/benchmarks/validity-study.json: regenerated (`validity_tool run`). The gaming rows for
  melody.leap_recovery and rhythm.accent_alignment drop (target gain 0.2318 to 0.1401 and 0.1586 to 0.1207), because
  the single-metric gaming edits that only removed the input now read unknown instead of a free legacy score; the
  rhythm.accent_alignment invariance (tempo x1.3, velocity x0.82) and known-group rows count 12 of 36 pieces as
  unknown (24 measured); all still pass.
- tests/resources/generated/engineering/rounds/round6/metric-cards/{harmony.dissonance_rate, melody.leap_recovery,
  rhythm.accent_alignment, arrangement.role_separation}.md, docs/metrics/metric-registry.json,
  tests/resources/generated/reference/metrics/metric-catalog.md and
  tests/resources/generated/engineering/rounds/round6/metric-validity.md: regenerated for the v2 definitions.
- docs/metrics/metric-schema-v1.json: `schema` accepts mg.metrics.v1 and mg.metrics.v2.
- tests/unit/test_metric_rhythm.cpp, test_metric_interval.cpp: the all-on-beat and no-leap cases now expect unknown.
  tests/unit/test_localization.cpp: localization is compared with the legacy reader.
- Not moved: every chart analyze, headroom and suggest output (cli.chart_bytes_mg3527), the `analyze` CLI goldens
  (cli.r6_studio_analyze_seeds), baseline_v1.txt and the runtime pin sets' v1 files.

## Dependencies

T001 -> T002/T003 -> T004 -> T006 (no engine edit before T004). US1 before US2's T009/T010; T011/T012 and T013/T014
are independent of US1.

## Phase 7: Convergence

- [x] T018 Name the `analyze` CLI (src/cli/main.cpp) among the legacy readers in spec.md's "Legacy readers" section and the computeMetricsLegacyV1 comment in include/midigenesis/analysis/analysis.h per FR-001 (partial)
