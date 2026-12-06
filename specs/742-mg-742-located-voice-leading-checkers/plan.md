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
- **metric reading** (`metric.voice/1`): the located findings and observation counts of the version-1 formulas of
  the four voice.* rate metrics, computed over a `Composition` with the same helpers `computeVoiceMetrics` uses, so
  findings / observations equals each metric's raw value exactly.

Reuse: the metric reading shares the sonority stream, skyline and sounding helpers of `src/analysis/metric_voice.cpp`;
the definitions reading calls `theory::checkFirstSpecies` for the parallel-perfect test of each pair transition and
`theory::checkInstrument` (with `theory::instrumentForTrack` for songs) for range.

## Predecessor and independence (binding)

- Based on MG-728 in progress: its `contracts/reference-cli.md` and spec requirement text at commit `695fa545`
  (merged into this branch for reading only; an earlier draft cited `b94d0e26`). Implement waits until MG-728 is
  reported done; the implementer re-reads MG-728's contracts/reference-cli.md (and the spec's requirement text, never
  its reading-decision table) before T001, because the contract may still change before MG-728 closes.
- **Independence rule (research red-team B5)**: the product author never opens `tests/r6/theory/reference/**`, MG-728's
  research.md, the reading-decision table (RD1-RD15) of its spec, the `blind-v1` copy under its spec
  directory, or the reading-decisions and adjudication sections of the protocol
  `docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md`. The merge of `695fa545` put the reference
  files in this worktree; they stay unopened. The
  reference is used only through `python -I tests/r6/theory/reference/theory_reference.py check NOTES.json`, as an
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
  `theory.voice_not_monophonic` (FR-010). Rule-level not-applicable reasons: `no_chord_map`, `no_key` (leading tone,
  seventh) and `no_upper_pair` (spacing with fewer than three voices); location level `unknown_chord`.
- `VoiceCheckReport checkVoiceLeadingMetric(const Composition&)`: metric reading; findings plus `observations` per
  rate metric id.
- `Result<VoicedPassage> voicedPassageFromNotes(const Json&)`: reads `mg.theory.notes/1` (already parsed; no file I/O);
  validation failures are `theory.notes_invalid` naming the field, with the same field list the MG-728 contract gives
  for its exit 5 (FR-010).
- `Result<VoicedPassage> voicedPassageFromComposition(const Composition&, std::vector<int> trackOrder = {})`: one voice
  per pitched track in the given order (default track order), voice name = track name, profile = the instrument
  profile `theory::instrumentForTrack(role, program)` resolves; key from `Composition::key` (`major` -> major; `minor`,
  `natural_minor`, `harmonic_minor`, `melodic_minor`, `aeolian` -> minor; anything else -> no key); chord map from
  `Composition::chords` (a span is known only when its `roman` is in the definitions vocabulary; seventh pitch class
  root + 10 for V7, ii7, viih7, iih7 and root + 9 for viio7).
- `Json findingToJson(const Finding&)`: the section 15 object.

### Definitions reading (rules from the frozen definitions only)

- Pair onsets E(i, j), transitions with D5, motion classes and |h| classes as definitions section 2.
- Parallel rules: for each D5-valid transition of every pair, `checkFirstSpecies({l1, l2}, {u1, u2},
  {strict = true, above = 0, lowLimit = 0, highLimit = 127})` gives `parallel-perfect` at index 1 exactly when both
  move in the same direction between equal perfect classes (0 or 7, by |h|); the checker then splits by class (7 ->
  `vl.parallel_fifths`, 0 -> `vl.parallel_octaves_unisons`) and drops octave shifts (both motions multiples of 12).
- Hidden outer, crossing (D1 onset-count reading: runs >= 2 over E(i, j); evidence `reading_d1: "onset_count"`), spacing (adjacent pairs without the lowest voice, |h| > 12, runs),
  leading tone and seventh (boundary procedure with merged spans, one-beat window, line ends, inner-voice and
  V4/3 -> I6 exceptions) are implemented directly from sections 5-7 and 9-10.
- Range: each voice's notes are put in a temporary `Track` and checked with `checkInstrument` against an
  `InstrumentProfile` holding the voice's [low, high] (all articulations allowed, polyphony 1); `range` issues become
  findings with subtype `above`/`below`.
- Location: `tick`; `bar`/`beat` from the composition's `TimeMap::tickToBar` for songs and from the section 2 formula
  for 4/4 480-PPQ note lists (the same numbers there). `beat` is a number (2.5 = eighth after beat 2).
- Order: tick, rule id, voices, subtype (FR-009). Evidence fields per the MG-728 contract table (same names), plus
  `reading`, `preprocess` (`none`) and, when `VoicedPassage.texture` is `pop`, `scope` (`convention` for spacing and
  crossing on a pair with the melody voice M and for leading tones in pad voices C1..C3; else `sourced`). The test
  passes the label's `texture` to the adapter; songs get texture `song` (no scope field).

### Metric reading (version-1 formulas, unchanged)

| metric | rules of its findings | observation | finding | voices / tracks |
|---|---|---|---|---|
| `voice.parallel_perfect_rate` | `vl.parallel_fifths` (class 7), `vl.parallel_octaves_unisons` (class 0) | each register-rank voice pair of an equal-size (n >= 2) transition where both voices move | same direction, same class 0 or 7 at both sonorities | `r<j>`,`r<i>` (rank from the bottom, upper first); tracks sounding those pitches at t2 |
| `voice.crossing_rate` | `vl.voice_crossing` | each part pair (lower median < higher median) at each pitched onset where both sound | lower part's highest pitch above the higher part's lowest | track names (higher part first); track indexes |
| `voice.spacing_wide_rate` | `vl.spacing_upper` | each sonority with >= 3 pitches | the first gap above the lowest pitch wider than 12 (one per sonority) | `r<i>`,`r<i-1>`; tracks sounding them |
| `voice.unresolved_tendency` | `vl.unresolved_leading_tone`, `vl.unresolved_seventh` | each tendency tone of a track's skyline line followed by another note | LT not followed by +1; seventh of a dominant-seventh chord not followed by -1/-2 | track name; track index |

Derived rate = findings / observations (findings of both rules where two are listed). The metric reading uses the
same helpers as `computeVoiceMetrics` (moved to `detail::` without change), so its counts are the metric's counts.

### Test approach

- **Test-first**: T-tasks write both test programs and the baseline before the checker exists (they fail to link or
  fail on missing findings).
- `core.r6_theory_voice_checkers` (args: dev fixture dir; optional `--python <exe> --reference <script>` passed by
  CMake only when `Python3_EXECUTABLE` is set):
  1. worked examples (passages `we-*` of the dev split, voice-leading rules): findings equal `expected`;
  2. development-split rule passages of the eight `vl.*` rules: positives exactly the planted finding; hard negatives
     no voice-leading finding; scoring as the MG-728 contract states (a rule in `expected` is scored by `expected`
     only, `expected_absent` covers the other rules); the rule-level not-applicable dict `{rule: reason}` equals
     `rules_not_applicable` restricted to `vl.*`; mismatches allowed only for passages on the test's own
     known-label-defects list (passage id + deciding definitions sentence, FR-004a), printed as `label_defects=<n>`;
  3. schema check of every finding (section 15 types, frozen hash, `label_source`, tick formula);
  4. refusal: a constructed overlapping voice gives `theory.voice_not_monophonic`;
  5. oracle (black box): for every passage of steps 1-2 run the reference `check` command (`python -I`), parse its
     `mg.theory.reference_result/1` and compare `vl.*` findings as multisets under the matching key and the rule-level
     not-applicable dicts; any disagreement fails with passage, rule and both lists; a non-zero exit of `check`
     (1 internal, 2 usage, 3 io, 5 validation) is an oracle failure that fails the test and is never counted as
     agreement; prints `oracle=ran passages=<n>` or `oracle=skipped` (no interpreter configured);
  6. independence scan (B5): the product sources (`src/theory/checkers_voice.cpp`, `src/analysis/metric_voice_findings.cpp`,
     `include/midigenesis/theory/checkers.h`) and the two test sources contain no `theory/reference` path fragment.
  OK line: `r6_theory_voice_checkers_check: OK passages=<n> findings=<m> oracle=<ran|skipped>`.
- `core.r6_theory_voice_consistency` (args: songs dir, baseline file):
  1. compile each R6-004 song (MGL, seed 20261203), compute voice.* metrics and the metric reading;
  2. for the four rate metrics: unknown iff observations 0; else derived rate == raw value (exact);
  3. all six voice.* values equal the committed baseline (written from main before any change; values printed with
     17 significant digits), and `voice.assignment_cost` / `voice.outer_contrary_motion` are reported as not derived
     from findings;
  4. perturbations: removing one finding, adding one observation, and flipping one finding's rule make the comparator
     report a disagreement (each must fail the comparison);
  5. determinism: the metric reading and the definitions reading of each song run twice give identical JSON.
  OK line: `r6_theory_voice_consistency_check: OK songs=24 comparisons=96 perturbations=<k>`.
- Existing suites stay green (prefixes `core.`, `evaluation.`, `governance.`, the goldens tests): no metric value or
  golden changes (FR-008).

### Evidence

`.autonomy/evidence/MG-742/`: count-check output, the two tests' logs from `tests/r6/theory/voice/` runs (command,
exit code, log sha256, revision), the full Release ctest summary and the core-release ctest summary.

## Assumptions

- A1: The MG-728 `check` command, result object, exit codes and matching rules are as at `695fa545`; a later change is
  re-read before implement (divergence note in spec).
- A2: The reference returns findings only for passages in `mg.theory.notes/1`; the oracle therefore covers the
  development split, not the songs (songs are compared with the metrics).
- A3: The metric reading's voice names for sonority ranks (`r0` = lowest) are product names only; the definitions
  reading uses declared voice names.
- A4: Python 3 is available wherever the gate runs; a build without it still runs every label check (oracle skipped,
  printed).
- A5: Performed-MIDI preprocessing is not part of this feature (Clarifications Q5).
- A6: Bar/beat for songs follow the song's meter map; for fixtures they equal definitions section 2.

## Known issues

- K1: Pop-texture spacing, crossing and pad leading-tone findings are a convention only (definitions section 16); this
  feature reports them with `scope: "convention"` in evidence (spec table "Performed MIDI and pop texture", FR-014) and
  does not separate pad voices.
- K2: Performed-MIDI preprocessing (definitions section 16, finding 3, assigned to MG-742 there; MG-725 red-team M10)
  is scoped out with the reason in the spec table: exact ticks, `preprocess: "none"` recorded per finding; quantisation
  and voice separation go to MG-874 with a new definitions file and fixtures (research ruling `55902b36`).
- K3: `voicedPassageFromComposition` treats each pitched track as one voice; a polyphonic track is refused
  (`theory.voice_not_monophonic`) in the definitions reading. Songs are therefore checked in the metric reading; voice
  separation for polyphonic tracks is a follow-up (definitions section 16).
- K4: The oracle step depends on MG-728 being merged; if the reference script is absent at implement time, the lead is
  told and implement does not start (schedule rule).

- K6: Preamble S5/S7 ask feature agents for the core-release build and tests; CLAUDE.md B6 (owner 2026-12-03) forbids
  agents to build `windows-msvc-core*`, so T021 leaves the core-release build and tests to the batch gate (the
  Qt-free rule stays guarded by `governance.qt_free_core` and the configure-time link check). Analyze LOW finding.
- K7: Analyze MEDIUM finding (accepted): the definitions reading on songs refuses polyphonic tracks, so its song-level
  use waits for voice separation (K3); songs are covered by the metric reading only.
- K8: Research ruling on MG-725's deferred majors (research/paper `55902b36`) binds this feature: C1 appoggiatura at
  tc is a known false-positive class of the leading-tone and seventh rules until MG-874; C2 no spacing, crossing or
  leading-tone verdicts on polyphonic pad tracks before MG-874 item 2 (pop findings in the separate class
  `scope: "convention"`); C3 crossing always named with the D1 onset-count reading (`reading_d1: "onset_count"` in
  crossing evidence). The K2 scope-out is the explicit one the ruling asks for.
- K9: /speckit-analyze ran 2 rounds: round 1 gave 1 HIGH (oracle disagreement handling undefined against label defects and reference defects) and 4 MEDIUM (privacy check, definitions-reading determinism, US2 scenario 4 scope, polyphonic songs), all remediated; round 2: 0 CRITICAL, 0 HIGH; remaining LOW: K6.
- K5: Owner rule 2026-12-05: after research red-teams this spec (blind), every finding gets a written disposition in
  `specs/742-mg-742-located-voice-leading-checkers/redteam-dispositions.md` before merge (task T000 placeholder in
  tasks.md; the file is written when the red-team report arrives).

## Complexity Tracking

None.
