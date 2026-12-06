# Implementation Plan: Located voice-leading checkers

**Branch**: `feat/mg-742-voice-leading` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/742-mg-742-located-voice-leading-checkers/spec.md`

## Summary

One Qt-free checker API in mg_core that reports located findings (`mg.theory.finding/1`, definitions section 15) for
the eight `vl.*` rules, in two readings kept apart by a `reading` field in every finding's evidence:

- **definitions reading** (`definitions`): the frozen definitions
  (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, sha256 `c89e75d8...a9a8`) applied to a voiced
  passage (voices in declared role order). Checked against the MG-725 development-split labels and the hand-worked
  examples, and against the MG-728 reference as a black-box oracle.
- **metric reading** (`metric.voice/1`): located metric findings under their own rule ids (`metric.voice.*`, schema
  `mg.theory.metric_finding/1`, `scope: "metric"`) and the observation counts of the version-1 formulas of the four
  voice.* rate metrics, computed over a `Composition` with the same helpers `computeVoiceMetrics` uses, so findings /
  observations equals each metric's raw value exactly (a descriptive rate, not construct validity).

Reuse: the metric reading shares the sonority stream, skyline and sounding helpers of `src/analysis/metric_voice.cpp`;
the definitions reading calls `theory::checkFirstSpecies` for the parallel-perfect test of each pair transition and
`theory::checkInstrument` (with `theory::instrumentForTrack` for songs) for range.

## Predecessor and independence (binding)

- Based on MG-728 in progress: its `contracts/reference-cli.md` and spec requirement text at commit `695fa545`
  (merged into this branch for reading only; an earlier draft cited `b94d0e26`). Implement waits until MG-728 is
  reported done; the implementer re-reads MG-728's contracts/reference-cli.md (and the spec's requirement text, never
  its reading-decision table) before T001, because the contract may still change before MG-728 closes.
- **Independence rule (research red-team B5)**: the product author never opens `scripts/experiments/theory_reference/**` (`tests/r6/theory/reference/**` before the MG-728 move), MG-728's
  research.md, the reading-decision table (RD1-RD15) of its spec, the `blind-v1` copy under its spec
  directory, or the reading-decisions and adjudication sections of the protocol
  `docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md`. The merge of `695fa545` put the reference
  files in this worktree; they stay unopened. The
  reference is used only through `python -I scripts/experiments/theory_reference/theory_reference.py check NOTES.json`, as an
  external oracle inside `core.r6_theory_voice_checkers`. The script path is passed by CMake as a test argument; no
  product source or test source names the reference directory (checked by a source scan in the same test). The MG-725
  generator's detector (`scripts/experiments/validity.py`) is not read either.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), as all of mg_core.

**Primary Dependencies**: mg_core only (core score/time/json, theory, analysis internals). No Qt, no network.

**Storage**: none at run time. Tests read committed fixtures: `tests/r6/theory/fixtures/dev/` (notes.json and
label.json of the development split) and `tests/fixtures/r6/main/songs/*.mgl` (R6-004 songs), plus the new committed
baseline `tests/r6/theory/voice/voice_metrics_baseline.json`.

**Testing**: two CTests in `tests/core/CMakeLists.txt`, programs linked into `mg_core_tests`:
`core.r6_theory_voice_checkers` and `core.r6_theory_voice_consistency` (PASS_REGULAR_EXPRESSION on the OK line,
TIMEOUT 300). Count check regex `^(core\.r6_theory_voice_checkers|core\.r6_theory_voice_consistency)` -> 2.

**Target Platform**: Windows x64; runs in every preset including the Qt-free core build.

**Project Type**: core library feature plus tests.

**Performance Goals**: a 4-voice, 4-bar passage checked in well under 10 ms; all 24 songs in the consistency test
under 10 s; the oracle loop (about 230 Python starts) under 120 s.

**Constraints**: Qt-free and network-free core (ADR 0001, `governance.qt_free_core`, `governance.architecture`); no file
I/O in the checker; deterministic order; offline, 0 USD; no change to metric values, specs, versions or goldens.

**Scale/Scope**: 8 rules x 2 readings; development split voice-leading passages (8 rules x 24 passages) plus the
voice-leading worked examples; 24 songs.

## Constitution Check

| principle | status |
|---|---|
| I. Native Windows toolchain | Pass: C++20/CMake; new sources are picked up by the existing mg_core glob; two test registrations. |
| II. Local-first, offline, deterministic core | Pass: Qt-free, no I/O or network in the checker; fixed output order. |
| III. Modular engines | Pass: checker beside the metrics; consumers (MG-745, theory CLI) call one API. |
| IV. Verified MIDI correctness | Pass: reads compositions and note lists only; writes nothing. |
| V. Test-first | Pass: both named tests and the baseline are written before the checker; negative cases (hard negatives, perturbations, refusal) included. |
| VI. Honest, measurable quality | Pass: agreement with the reference is reported as inter-implementation agreement, never accuracy; labels are the pass criterion. |
| VII. Provenance, privacy, licence | Pass: rules from the frozen definitions and cited sources only; no copied code; MIT kept. |

No violations; Complexity Tracking is empty.

## Project Structure

### Documentation (this feature)

```text
specs/742-mg-742-located-voice-leading-checkers/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── voice-checker-api.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/theory/checkers.h          # public API: VoicedPassage, Finding, NotApplicable, VoiceCheckReport,
                                               # checkVoiceLeading (definitions), checkVoiceLeadingMetric (metric reading),
                                               # voicedPassageFromNotes(Json), voicedPassageFromComposition, findingToJson
src/theory/checkers_voice.cpp                  # definitions reading (sections 2-10), adapters, JSON form
src/analysis/metric_voice_findings.cpp         # metric reading (next to metric_voice.cpp; uses metric_families.h)
src/analysis/metric_voice.cpp                  # behaviour-preserving: pitchedOnsets, soundingAt, chordSoundingAt move
src/analysis/metric_families.h                 #   from the anonymous namespace into detail:: (declared here)
tests/r6/theory/voice/voice_checkers_check.cpp      # core.r6_theory_voice_checkers
tests/r6/theory/voice/voice_consistency_check.cpp   # core.r6_theory_voice_consistency
tests/r6/theory/voice/voice_metrics_baseline.json   # six voice.* values per R6-004 song from main before any change
tests/core/CMakeLists.txt                      # two mg_test_program + add_test entries
```

**Structure Decision**: the definitions reading lives in the theory module as the plan entry names; the metric reading
lives in the analysis module because it needs the private analysis helpers of metric_voice.cpp (the theory module never
includes a private analysis header). Both are declared in the one public header `include/midigenesis/theory/checkers.h`
(one checker API). mg_core is one static library, so no link edge changes.

## Design

### API (see contracts/voice-checker-api.md)

- `Result<VoiceCheckReport> checkVoiceLeading(const VoicedPassage&, const VoiceCheckOptions&)`: definitions reading;
  `options.rules` selects rules (default all eight). Refuses a non-monophonic voice with
  `theory.voice_not_monophonic` (FR-010). Rule-level not-applicable reasons: `no_chord_map` (takes precedence), `no_key`
  (leading tone, seventh), `no_upper_pair` (spacing with fewer than three voices), `input_out_of_scope` with cause
  `meter`, `ppq`, `off_grid` or `short_gap` (every rule but range, FR-016); location level `unknown_chord` (one per rule
  and boundary tick) and `key_change` (song adapter).
- `MetricReport checkVoiceLeadingMetric(const Composition&)`: metric reading; `mg.theory.metric_finding/1` findings
  with `metric.voice.*` rule ids plus `observations` per rate metric id (FR-006).
- `Result<VoicedPassage> voicedPassageFromNotes(const Json&, std::string texture = {})`: reads `mg.theory.notes/1`
  (already parsed; no file I/O); validation failures are `theory.notes_invalid` naming the field, with the MG-728
  exit-5 field list plus `rank` == array position (FR-010, FR-003).
- `Result<VoicedPassage> voicedPassageFromComposition(const Composition&, std::vector<int> trackOrder = {})` (FR-017):
  - role order: given `trackOrder` (a subset is allowed; an unknown or drum index is `theory.notes_invalid`), else
    pitched tracks sorted by median pitch, highest first, ties by track index; drums excluded; declared once, never
    recomputed per onset;
  - names: track name, made unique as `<name>#<track>` when duplicated; `tracks` = composition track indexes;
  - profile: `theory::instrumentForTrack(role, program)`;
  - key per tick: `Composition::key` then each `KeyChange` from its bar; `major` -> major; `minor`, `natural_minor`,
    `harmonic_minor`, `melodic_minor`, `aeolian` -> minor; another scale or a key that is only the default (`Composition::keyDeclared`
    false) -> no key;
  - chord map: each `ChordEvent`'s roman derived from `root` and `pitchClasses` relative to the key at its onset by the
    quality table below (the stored `roman` is used only when it is already in the vocabulary); a span whose quality or
    degree has no entry is `unknown`; a boundary between spans in different keys is `key_change`;
  - timing scope: meter from `TimeMap`, PPQ from the composition (FR-016).
- `Json findingToJson(const Finding&)`, `Json reportToJson(...)`: sorted keys.

Quality table (pitch classes relative to the root): major triad {0, 4, 7}, minor {0, 3, 7}, diminished {0, 3, 6},
dominant seventh {0, 4, 7, 10}, minor seventh {0, 3, 7, 10}, diminished seventh {0, 3, 6, 9}, half-diminished
{0, 3, 6, 10}. Degree = (root - tonic) mod 12 mapped to the scale degree of the key (major: 0 I, 2 ii, 4 iii, 5 IV,
7 V, 9 vi, 11 vii; minor: 0 i, 2 ii, 3 III, 5 iv, 7 V, 8 VI, 11 vii); the (degree, quality) pair gives the roman of the
definitions vocabulary (for example major key degree 7 dominant seventh -> V7; minor key degree 2 half-diminished ->
iih7); any other pair -> unknown. Seventh pitch class = root + 10 (V7, ii7, viih7, iih7) or root + 9 (viio7).

### Definitions reading (rules from the frozen definitions only)

- Pair onsets E(i, j), transitions with D5, motion classes and |h| classes as definitions section 2.
- Parallel rules: for each D5-valid transition of every pair, `checkFirstSpecies({l1, l2}, {u1, u2},
  {strict = true, above = 0, lowLimit = 0, highLimit = 127})`; the transition is parallel-perfect when the result holds a
  violation whose `rule` is `parallel-perfect` (filtered by rule, not by index); the checker splits by class (7 ->
  `vl.parallel_fifths`, 0 -> `vl.parallel_octaves_unisons`) and drops octave shifts (both motions non-zero multiples of
  12 in the same direction). Unit cases 3a-3d, 4a-4b and the crossed pair pin this use.
- Hidden outer, crossing (D1 onset-count reading: runs >= 2 over E(i, j), not over a global grid; evidence
  `reading_d1: "onset_count"`), spacing (adjacent pairs without the lowest voice, |h| > 12, runs), leading tone and
  seventh (merged spans, bass at span onset, change of function, closed window [tc, tc + 480], line ends, inner-voice
  exception for inner voices only, V4/3 -> I6 exception) are implemented directly from sections 5-7 and 9-10, with the
  product reading decisions below.
- Range: each voice's notes are put in a temporary `Track` with note ids = index + 1 (asserted unique) and checked with
  `checkInstrument` against an `InstrumentProfile` holding the voice's [low, high] (all articulations allowed,
  polyphony 1); `range` issues become findings with subtype `above`/`below`.
- Input scope (FR-016): before the timing-dependent rules run, the checker tests meter 4/4 throughout, PPQ 480, every
  onset and end on the 40-tick grid, and no rest shorter than 120 ticks between two notes of a voice; the first failing
  cause gives `input_out_of_scope` for every rule but range.
- Location: `tick`; for songs `bar = tickToBar(tick).bar + 1` and `beat = 1 + offset / ticksPerBeat` (TimeMap counts
  from 0); for 4/4 480-PPQ note lists the section 2 formula (the same numbers there). `beat` is a number.
- Evidence: the MG-728 contract table fields plus `reading` (`definitions`), `preprocess` (`none`), `scope` and `kind`:
  in a passage with texture `pop` every `vl.spacing_upper`, `vl.voice_crossing` and `vl.unresolved_leading_tone`
  finding is `scope: "convention"`, `kind: "observation"`; all other definitions findings `scope: "sourced"`,
  `kind: "verdict"`. Leading-tone and seventh findings add `possible_appoggiatura: true` when the resolution pitch is
  not a pitch class of the starting span (C1).
- Order: tick, rule id, voices, subtype (FR-009). No rate is computed from definitions findings (FR-018).

### Product reading decisions (recorded; reversible)

| id | open point | product reading | deciding sentence (definitions) | status |
|---|---|---|---|---|
| P-RD1 | held or prepared tendency tones (red-team M4): a leading tone or seventh whose note began before the ending span [ta, tc) | Literal reading: only a note with onset in [ta, tc) is checked; a note held from before ta (a prepared seventh IV -> ii7 -> V with the alto tied, or a leading tone tied across V -> V7 into I) is not checked at tc and gives no finding; the voice that "holds it at the change" (section 10) is read as the voice whose last note with onset in [ta, tc) has the seventh's pitch class. | Section 9 step 1: "n is the voice's last note with onset in [ta, tc)"; section 10 applies "steps 2 and 3 of section 9". | Recorded now; ambiguity sent to research for MG-874; micro-cases pin this reading; an oracle disagreement on such a case is triaged as reading-dependent. |

### Metric reading (version-1 formulas, unchanged; own rule ids)

| metric | rule ids of its findings | observation | finding | voices / tracks | witness |
|---|---|---|---|---|---|
| `voice.parallel_perfect_rate` | `metric.voice.parallel_fifths` (class 7), `metric.voice.parallel_octaves_unisons` (class 0) | each register-rank voice pair of an equal-size (n >= 2) transition where both voices move | same direction, same class 0 or 7 at both sonorities | `r<j>`,`r<i>` (rank from the bottom, upper first); tracks sounding those pitches at t2 | the two sonorities (ticks, pitch lists) |
| `voice.crossing_rate` | `metric.voice.crossing` | each part pair (lower median < higher median) at each pitched onset where both sound | lower part's highest pitch above the higher part's lowest | track names (higher part first); track indexes | tick, both parts' sounding pitches |
| `voice.spacing_wide_rate` | `metric.voice.spacing_wide` | each sonority with >= 3 pitches | the first gap above the lowest pitch wider than 12 (one per sonority) | `r<i>`,`r<i-1>`; tracks sounding them | tick, sonority pitches |
| `voice.unresolved_tendency` | `metric.voice.unresolved_leading_tone`, `metric.voice.unresolved_seventh` | each tendency tone of a track's skyline line followed by another note | LT not followed by +1; seventh of a dominant-seventh chord not followed by -1/-2 | track name; track index | tick, pitch, next pitch, chord (seventh) |

Every metric finding has schema `mg.theory.metric_finding/1`, `scope: "metric"`, `kind: "observation"`,
`reading: "metric.voice/1"`. Derived rate = findings / observations (both rule ids where two are listed): a
descriptive share of located instances, never a construct-validity claim (C15-R1, C03-R1). The metric reading uses the
same helpers as `computeVoiceMetrics` (moved to `detail::` without change), so its counts are the metric's counts.

### Test approach

- **Test-first**: T-tasks write both test programs and the baseline before the checker exists (they fail to link or
  fail on missing findings).
- **Scoring**: the shared exact-multiset scoring rule of the MG-728 contract (`contracts/reference-cli.md`, section
  "Shared exact-multiset scoring rule", commit `481d4333`), FR-015.
- `core.r6_theory_voice_checkers` (args: dev fixture dir, product source root, `--python <exe> --reference <script>`
  whenever CMake found `Python3_EXECUTABLE`; the test fails when they are missing):
  1. worked examples (`we-*`, sections 3-10): the `vl.*` findings multiset equals `expected` exactly; the
     not-applicable dict is not compared (labels carry none; MG-874);
  2. development-split rule passages of the eight `vl.*` rules: per scored rule the findings multiset equals `expected`
     exactly; `expected_absent` rules without `expected` entries have no finding; the rule-level not-applicable dict
     equals `rules_not_applicable` restricted to `vl.*`; the 24 cadence passages: no finding of their `vl.*`
     `expected_absent` rules; mismatches allowed only for passages on the test's own known-label-defects list (FR-004a),
     printed as `label_defects=<n>`;
  3. schema check of every finding (section 15 types, frozen hash, `label_source`, tick formula, `reading`,
     `preprocess`, `scope`, `kind`, `reading_d1` on crossing; no other evidence keys than the contract table and these);
     pop passages: spacing, crossing and leading-tone findings are `convention`/`observation`;
  4. refusals and scope: overlapping voice -> `theory.voice_not_monophonic`; each MG-728 exit-5 field and rank !=
     position -> `theory.notes_invalid`; meter, PPQ, off-grid onset and a 10-tick gap -> `input_out_of_scope`;
  5. product-side micro-cases (FR-017), each built in the test from the definitions text: closed window at tc + 480;
     bass at span onset with merged V7 -> V4/3; span merge V|V|I; chord-map gap -> `unknown_chord`; crossing runs over
     E(i, j); inner-voice exception not for the bass; octave shift in a chorale inner pair and +12/+24;
     `no_chord_map` over `no_key`; P-RD1 prepared seventh and tied leading tone; an appoggiatura sets
     `possible_appoggiatura`; checkFirstSpecies unit cases 3a-3d, 4a-4b, crossed pair; song adapter cases (register
     order on a track list in DRUMS, BASS, KEYS, LEAD order; chord symbols -> romans; a key change -> `key_change`; a
     default-only key -> `no_key`; duplicate names; trackOrder subset);
  6. oracle (black box): for every passage of steps 1-2 run the reference `check` command (`python -I`, at most 4 at
     once), parse `mg.theory.reference_result/1`, compare by the shared rule; a non-zero exit is an oracle failure; a
     disagreement fails unless the passage is on the known-label-defects list; triage as spec US3 scenario 2;
  7. independence scan (a proxy, B5): product and test sources contain no `theory/reference` path fragment;
  8. determinism: each dev passage checked twice gives identical `reportToJson` bytes.
  OK line: `r6_theory_voice_checkers_check: OK passages=<n> findings=<m> label_defects=<k> oracle=ran passages=<n>`;
  PASS_REGULAR_EXPRESSION requires `oracle=ran` (a skipped oracle fails, red-team M7).
- `core.r6_theory_voice_consistency` (args: songs dir, baseline file):
  1. compile each R6-004 song (MGL, seed 20261203), compute voice.* metrics and the metric reading;
  2. for the four rate metrics: unknown iff observations 0; else derived rate == raw value (exact);
  3. witness check: every metric finding's witness re-derived from the song at its tick; a one-tick shift of one
     finding must fail the witness check;
  4. coverage floor: each of the four metrics has at least one finding over the 24 songs and
     `metric.voice.unresolved_seventh` at least one; counts printed per metric;
  5. all six voice.* values equal the committed baseline (17 significant digits); `voice.assignment_cost` and
     `voice.outer_contrary_motion` reported as not derived from findings;
  6. perturbations: remove one finding, add one observation, relabel one finding to another metric's rule id, shift
     one finding by one tick: each must be detected;
  7. determinism: the metric reading of each song run twice gives identical JSON.
  OK line: `r6_theory_voice_consistency_check: OK songs=24 comparisons=96 witnesses=<n> perturbations=4`.
- Existing suites stay green (prefixes `core.`, `evaluation.`, `governance.`, the goldens tests): no metric value or
  golden changes (FR-008).

### Evidence

`.autonomy/evidence/MG-742/`: count-check output, the two tests' logs (command, exit code, log sha256, revision, the
`oracle=ran` line), the full Release ctest summary; `specs/742-mg-742-located-voice-leading-checkers/oracle-changes.md`
(every oracle-prompted product change with passage and deciding sentence; "none" when empty).

## Assumptions

- A1: The MG-728 `check` command, result object, exit codes and matching rules are as at `695fa545`, and the shared
  exact-multiset scoring rule as at `481d4333`; a later change is re-read before implement (divergence note in spec).
- A2: The reference returns findings only for passages in `mg.theory.notes/1`; the oracle therefore covers the
  development split, not the songs (songs are compared with the metrics).
- A3: The metric reading's voice names for sonority ranks (`r0` = lowest) are product names only; the definitions
  reading uses declared voice names.
- A4: Python 3 is found by CMake in every preset that runs `core.r6_theory_voice_checkers` (Release and the gate's
  core-release); without it the test fails by design (M7).
- A5: Performed-MIDI preprocessing is not part of this feature (Clarifications Q5, FR-016).
- A6: Bar/beat count from 1 (TimeMap's 0-based bar plus 1).
- A7: Development-split agreement with the reference is a development check; E51 (MG-808) counts agreement on the test
  split only.

## Known issues

- K1: Pop-texture spacing, crossing and leading-tone findings are observations (`scope: "convention"`); this feature
  does not separate pad voices (MG-874 item 2).
- K2: Performed-MIDI preprocessing (definitions section 16; MG-725 red-team M10) is scoped out with an explicit signal
  (`input_out_of_scope`); quantisation and voice separation go to MG-874 (research ruling `55902b36`).
- K3: A polyphonic song track is refused by the definitions reading; songs are covered by the metric reading.
- K4: The oracle step depends on MG-728 being merged; if the reference script is absent at implement time, the lead is
  told and implement does not start (schedule rule).
- K5: Owner rule 2026-12-05: every red-team finding has a written disposition in `redteam-dispositions.md` before merge
  (done for the MG-742 blind red team, 19 findings).
- K6: Preamble S5/S7 ask feature agents for the core-release build and tests; CLAUDE.md B6 forbids agents to build
  `windows-msvc-core*`, so T021 leaves them to the batch gate. Analyze LOW finding.
- K8: Research ruling `55902b36` binds this feature (spec C1-C3).
- K9: /speckit-analyze ran 2 rounds before the red team (0 CRITICAL, 0 HIGH); round 3 after the red-team fold-in is
  recorded in K10.
- K10: /speckit-analyze round 3 (after the red-team fold-in): 0 CRITICAL, 0 HIGH; 2 MEDIUM/LOW recorded as K12, K13;
  checklists re-ticked (build.md 38/38, requirements.md 16/16).
- K12 (MEDIUM, accepted): the `input_out_of_scope` thresholds (40-tick grid, 120-tick gap) must not fire on any
  development-split passage (constructed, quantised, rests of at least a quarter); if one does at implement time, the
  test fails and the threshold or the passage is resolved from the definitions' input-scope text and logged, never by
  silently skipping the passage.
- K13 (LOW): `input_out_of_scope` and `key_change` are product-side not-applicable reasons absent from the MG-728
  contract; they cannot occur on the development split (in scope, one key), so the oracle's not-applicable comparison is
  unaffected; MG-808 must treat them as product-only.
- K11: Deferred to other features (spec Assumptions): worked-example label content and the P-RD1 ambiguity -> MG-874;
  reference maintainers barred from `src/theory/checkers_voice.cpp` and versioned reference fixes -> MG-728;
  test-split-only agreement -> MG-808.

## Complexity Tracking

None.
