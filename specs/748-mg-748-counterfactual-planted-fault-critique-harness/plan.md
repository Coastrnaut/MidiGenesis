# Implementation Plan: Counterfactual planted-fault critique harness

**Branch**: `feat/mg-747-804-critique-check` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/748-mg-748-counterfactual-planted-fault-critique-harness/spec.md (MG-748, R6-161)

## Summary

Two mg_core pieces and one studio command. (1) A planting file beside the frozen MG-681 suite
(`include/midigenesis/analysis/critique_faults.h`, `src/analysis/critique_faults.cpp`, namespace `mg::analysis`)
plants the six frozen critique fault classes at sizes 2 and 8 bars, deterministically from (song, class, size, seed),
with a label from construction. (2) The harness (`include/midigenesis/orchestration/critique_counterfactual.h`,
`src/orchestration/critique_counterfactual.cpp`, namespace `mg::orch`) checks the frozen mapping table by sha256, runs
six arms on the faulted and the original song (critic at 0.10/0.15/0.25, guard facts, diagnosis localisation, mock
commentary), and scores each pair with a pure function (mention, persistence, exact random-locator baseline, points
away). (3) `studio critique counterfactual` (`src/cli/studio_critique_counterfactual.cpp`) serialises it.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets (agents: agent-ninja-release)
**Primary Dependencies**: mg_core (analysis/transform_suite.h `compositionSha256`, core/random.h `RandomStream`,
analysis/localization.h, orchestration/independent_critic.h, orchestration/specialist_stage.h `specialistGuardFacts`,
orchestration/critique_check.h `splitCritique`, core/sha256); mg_studio_cli (studio_core.h)
**Storage**: none; the mapping table is embedded in the harness and committed as
`tests/r6/critique/counterfactual/mapping.json` (byte-identical, LF)
**Testing**: `ctest --preset windows-msvc-release -R "^(core\.r6_critique_counterfactual|cli\.r6_critique_counterfactual)"`
**Target Platform**: Windows x64
**Project Type**: core library + CLI
**Performance Goals**: one song, 12 pairs, six arms in well under 60 s Release (the CLI test bounds it with classes/sizes)
**Constraints**: Qt-free core; offline, zero outbound connections, 0 USD; deterministic canonical JSON (no clock, path or
machine data in the result); integer planting arithmetic and the portable RandomStream only
**Scale/Scope**: ~350 lines planting, ~450 lines harness, ~180 lines CLI, 2 tests

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | MSVC + CMake; new files picked up by the existing module globs |
| II Offline deterministic | PASS | seeded RandomStream substreams; no provider; mock arm is a rendered template, labelled `mock`, 0 USD |
| III Modular | PASS | planting in mg_core analysis, harness in mg_core orchestration, CLI serialises only; no Qt |
| IV Locks/approvals | PASS | read-only command; faulted songs exist only in memory; locked notes and tracks are never edited |
| V Test-first | PASS | the two named tests and the hand-built answer key are written before the harness |
| VI Honest quality | PASS | construct stated narrowly (support and sensitivity, not musical judgement); mock never counted as a model |
| VII Provenance | PASS | every pair carries its label (class, size, seed, track, bars, edits, input and output hashes); mapping hash in output |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/analysis/critique_faults.h          (new: classes, sizes, plantCritiqueFault)
src/analysis/critique_faults.cpp                         (new, mg_core)
include/midigenesis/orchestration/critique_counterfactual.h  (new: mapping, arms, scorePair, runCounterfactual)
src/orchestration/critique_counterfactual.cpp            (new, mg_core)
src/cli/studio_critique_counterfactual.cpp               (new: `critique counterfactual`)
src/cli/studio_core.h, src/cli/studio_commands.cpp       (addCritiqueCounterfactualCommand)
src/cli/studio_core.cpp                                  (--classes, --sizes, --arms, --mapping options)
tests/r6/critique/counterfactual/mapping.json            (frozen table, LF)
tests/r6/critique/counterfactual/answer-key.json         (hand-built scoring key)
tests/r6/critique/counterfactual/counterfactual_check.cpp (core.r6_critique_counterfactual)
tests/r6/critique/counterfactual/r6_critique_counterfactual.cmake (cli.r6_critique_counterfactual)
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt      (registrations)
```

## Design decisions

- **D1 Fault classes (frozen, version 1)**. Target track: the top voice as in R6-018/MG-681 (first pitched Lead track,
  else the highest mean pitch), except `bass_non_chord_tones` (the bass track as in MG-681). Window: `size` consecutive
  bars; candidate windows are every start bar where the window fits in the song and the class finds at least two
  editable (unlocked) notes; one is drawn with `RandomStream(seed).substream("critique_fault.<class>.<size>")`.
  - `register_collision`: needs a bass track (`no_bass`); every top-voice note starting in the window moves down by
    whole octaves until it is at or below the highest bass pitch sounding in the window (pitch stays >= 0).
  - `off_key_notes`: every top-voice note in the window whose pitch class is in the key scale moves one semitone to an
    off-scale neighbour (+1 if off-scale, else -1); notes already off-scale are left.
  - `leap_insertion`: every second onset of the top voice in the window (onset order, 2nd, 4th, ...) moves up an octave
    (+12, at most 127; else down 12), lowering stepwise motion.
  - `density_spike`: every top-voice note in the window with duration >= 2 ticks is split in two equal halves (the
    second half is a new note with a new id, same pitch and velocity).
  - `flattened_velocity`: every top-voice note in the window gets velocity 64; notes already at 64 are not edits.
  - `bass_non_chord_tones`: needs a bass track (`no_bass`) and chords (`no_chords`); every bass note in the window that
    starts under a chord and is a chord tone moves to a semitone neighbour outside the chord (+1 first, else -1).
  Skips: `too_short` (song shorter than the size), `no_bass`, `no_chords`, `no_track`, `no_eligible_window`.
- **D2 Label** (`midigenesis.r6.critique_fault_labels.v1`): schema, version, song, class, size, seed, track (name),
  track_index, track_id, bar and bar_last (1-based inclusive), section at the first bar, edits
  `[{id, field: pitch|velocity|duration|added, from, to}]` in (track, onset, id) order, input_sha256, output_sha256.
- **D3 Mapping table (frozen)**: embedded in the harness as the exact bytes of `mapping.json`; `kMappingSha256` is the
  sha256 of those bytes. `runCounterfactual` takes the table text; a text whose sha256 differs is refused
  (`counterfactual.mapping_changed`), before any arm runs. The table lists per class the expected metric ids (all
  registered, symbolic, localisable) and guard-fact names, plus the frozen guard bands: stepwise_share outside
  [0.30, 0.90], strong_beat_chord_tones below 0.5, register_overlap above 0.5. Classes without a guard fact
  (`density_spike`, `flattened_velocity`) have the guard arm `not_applicable` and leave its denominators.
- **D4 Arms** (run on the faulted song and once on the original): `critic@0.10`, `critic@0.15`, `critic@0.25` (the
  shipped independent critic, default metrics, offline, no provider); `guard` (for every pitched non-drum track and
  every score section, or the whole song without sections, `specialistGuardFacts` on a copy holding only the section's
  bars; a band violation is a finding on that track and section); `diagnose` (`localizeMetric` on each expected metric,
  all slice kinds, threshold 0.15; each flagged slice is a finding); `mock` (the `critic@0.15` findings rendered as one
  sentence each, "`<metric>` is `<value>` in bars `<a>`-`<b>` [on track `<name>`]." and read back with the MG-723
  splitter; a statement with a metric and a bar locator is a finding; label `mock`, cost_usd 0).
- **D5 Finding**: metric, first bar (1-based), bars, track_index (-1 = all tracks). Critic and diagnose track slices
  cover the whole song on one track; bar and phrase slices cover all tracks.
- **D6 Scoring (pure, `scorePair`)**: counted findings = findings of an expected metric (or guard fact) whose track is
  the planted track or -1. Mentioned = some counted finding overlaps [bar-1, bar_last+1]. Persisted = the same test on
  the original's findings. Baseline = 1 - prod(1 - p_i) over counted faulted findings, p_i = (number of start bars
  s in 1..N-w_i+1 whose span overlaps the widened window) / (N-w_i+1), N = song bars, w_i = min(width, N). Points away
  = counted findings > 0 and not mentioned (RT-C05-1). Baseline is rounded to 6 decimals in output.
- **D7 Summaries per arm**: pairs (scored, applicable), mentioned, recall, persisted, persistence_rate (persisted among
  mentioned), mean_baseline, points_away; plus `mock.carry_through` = share of pairs where mock and critic@0.15 agree
  on mentioned. Outcome `scored` when every requested pair is scored, else `incomplete`.
- **D8 CLI**: `studio critique counterfactual --input <song> [--classes a,b] [--sizes 2,8] [--arms ...]
  [--song-id ID] [--mapping FILE] [--seed N]`; usage errors `studio.usage.critique_counterfactual` (2); a mapping file
  that cannot be read `studio.io.mapping` (3); a changed mapping `studio.validation.mapping_changed` (5). Seed default 0
  (experiments pass theirs). Read-only.
- **D9 Baseline exact, not permuted** (reversible lead decision): E47's text names 1,000 permutations; the exact
  expectation is the limit of that permutation mean, removes Monte-Carlo noise and keeps output byte-stable. The E47
  analysis (MG-803) records the deviation.

## Known issues

- The track-finding span (whole song) means a track finding on the planted track always overlaps; its baseline p is 1,
  so it cannot raise recall above the baseline (by construction, documented).
- Guard facts are computed on per-section copies; register_overlap of a section copy compares only with ranges of
  other tracks inside the same section (the intended local view).
- Analyze round 1 (0 critical, 0 high): E1 (medium) offline is asserted by running every arm without a provider and
  reporting cost 0 per arm; C1 (low) the key scale for `off_key_notes` comes from the theory scale of `key.scale`
  (falling back to major when the name is unknown); F1 (low) the baseline deviation from E47 is recorded (D9, FR-005).
