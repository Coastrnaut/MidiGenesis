# Implementation Plan: Studio theory CLI

**Branch**: `feat/mg-745-876-theory-followons` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Three read-only studio commands in the R6-061 command table, in one new handler file `src/cli/studio_theory.cpp`
(mg_studio_cli, Qt-free, collected by `src/cli/studio_sources.cmake`): `theory check` (the MG-742 definitions reading
and metric reading and the MG-753 cadence checker, filtered by `--rules`), `theory key` (the MG-736 key module with
`--mode`, `--profile`, `--bass-weight`) and `theory export-notes` (the `mg.theory.notes/1` note list). The reader
contract is `docs/lab/engineering/rounds/round6/contracts/theory-checkers.md`. Equality with the product library is
checked by a small mg_core oracle program on the same project files the CLI reads.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); CLI tests in CMake script mode.
**Primary Dependencies**: mg_core (theory/checkers.h, theory/checkers_harmony.h, analysis/key_estimate.h), mg_studio_cli.
**Storage**: none (read-only commands; `--out` through the shared output rules).
**Testing**: `cli.r6_theory_check`, `cli.r6_theory_key`, `cli.r6_theory_export_notes` (cmake -P over `midigenesis_ws`
and the oracle `r6_theory_cli_oracle`).
**Target Platform**: Windows x64. **Project Type**: CLI. **Performance**: well under a second per song.
**Constraints**: Qt-free, offline, deterministic, R6-061 exit classes only. **Scale**: the 24 R6-004 songs.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchain | C++/CMake only; tests are cmake scripts | pass |
| II Offline deterministic core | read-only wrapper over pure mg_core functions | pass |
| III Modular engines | no second checker or key estimator; calls the product functions | pass |
| V Test-first, evidence | three named tests first; evidence under .autonomy/evidence/MG-757/ | pass |
| VI Honest quality | findings are observations; `outcome` names presence, not quality | pass |
| VII Provenance, privacy | no paths or credentials in output | pass |

Post-design: unchanged.

## Design

### Commands (contracts/theory-cli.md, reader contract theory-checkers.md)

- `theory check [--rules all|<id>[,<id>...]]`: rule families: `voice` (definitions reading: `voicedPassageFromComposition`
  then `checkVoiceLeading` with the selected `vl.*` ids; refusal -> `{error: {code, message}}`), `metric`
  (`checkVoiceLeadingMetric`, findings filtered to the selected `metric.voice.*` ids, observations unchanged), `cadence`
  (`checkCadences`, included when `cad.type` is selected). Each family is the product's canonical JSON. Result:
  `{schema: "mg.studio.theory_check/1", rules: [...], families: {voice, metric, cadence}, family_outcomes,
  rule_outcomes, outcome, input, notes_sha256 | note_list_sha256, realisation}`; outcome findings > refused >
  classified > clean > not_applicable (red team M2). Unknown id -> `studio.usage.rules` (2). Families with no
  selected rule are omitted. `--notes FILE` (red team B3) reads a mg.theory.notes/1 list with the theory-fixture
  reader (`voicedPassageFromNotes`, ppq 480 and 4/4) and runs the vl.* rules; metric and cadence are not_applicable;
  with `--input`: `studio.usage.input` (2); unreadable `studio.io.notes` (3); bad JSON `studio.parse.notes`.
  `--humanize off` (red team M1) is accepted for an MGL plan (the MGL compiler never humanises) and refused with
  `studio.theory.realisation_unknown` (7) for a recorded song; any other value fails the catalog parameter schema (`studio.usage.params`, 2); `--humanize` with `--notes` is
  `studio.usage.humanize` (2).
- `theory key [--mode shipped|notes_only] [--profile kk|temperley] [--bass-weight W]`: options JSON from the flags
  (bass weight parsed as a number; non-number -> `key.invalid_option`), `keyOptionsFromJson`, `estimateKeyWith`,
  `toJson`. Result `{schema: "mg.studio.theory_key/1", options: {...as given}, key: <module JSON>, outcome: "defined" |
  "undefined"}`. `key.unknown_option` / `key.invalid_option` -> exit 2 (added to the usage codes of the exit table).
- `theory export-notes [--passage-id ID] [--out FILE] [--humanize off]` (red team B1, B2, M1): the note list is
  what the product adapter scores, `voicedPassageFromComposition`: voices in its median-pitch order (rank, profile
  name, instrument range, track index), notes `{tick, dur, pitch}`; chords from its spans (recomputed roman,
  seventh) with the chord symbol and bass; key = the single key per tick, null with `key_change` when it changes,
  `key_mode_not_major_minor` or `key` when undeclared; phrase ends = the section phrase ends of
  `checkCadencesChordMap` that are chord onsets; `bars` from the time map. `not_carried` names what the list cannot
  hold (refusal reasons: meter_not_4_4, ppq_not_480, meter_change, voice_not_monophonic:<name>, roman_unknown,
  overlapping_chords_dropped, velocity, drum_and_percussion_tracks, product_out_of_scope:<cause>); `reference`
  {outcome runs | refused, refused_because}; `voice_order` "median_pitch"; `notes_sha256`, `realisation`,
  `checker_version`. With `--out` the canonical bytes (sorted keys, compact, final LF) go through
  `Invocation::writeOutput`.
- Registration: `addTheoryCommands(Registry&)` in studio_core.h and studio_commands.cpp; option mapping in
  studio_core.cpp: `rules`, `mode`, `profile`, `bass-weight` -> `bass_weight`, `passage-id` -> `passage_id`; exit
  table: `studio.usage.rules`, `key.unknown_option`, `key.invalid_option` -> 2.
- Catalog: params and output schemas, side effect read, base revision none, examples; regenerate the command catalog,
  the studio action audit and its coverage map row (tests/cli/studio/audit/coverage-map.json).

### Tests (tests/r6/theory/cli/)

- `theory_cli_oracle.cpp` (mg_core only): `check <project> <rules>`, `key <project> <mode> <profile> <bw>`,
  `notes <project> <passage-id>` print the product's canonical JSON for a project file.
- `theory_check_cli.cmake`: compile each of the 24 R6-004 songs to a project (`midigenesis mgl compile --project`,
  seed 1); `studio theory check --input <proj> --rules all --json` exit 0; `result.families` equals the oracle; three
  songs also equal committed goldens `goldens/<song>.check.json`; `--rules vl.parallel_fifths,cad.type` keeps only
  those; unknown rule -> exit 2 `studio.usage.rules`; outcome rule.
- `theory_key_cli.cmake`: each mode x profile on the 24 songs equals the oracle; three goldens; `--profile as` -> 2
  `key.unknown_option`; `--bass-weight 0` and `abc` -> 2 `key.invalid_option`.
- `theory_export_cli.cmake`: on fixture SMFs (two-voice, chorale, pop) the carried fields equal the fixture note list;
  on the fixture MGL the voices equal and chords carry the MGL symbols; `--out` writes the same bytes; no absolute
  path in any output.

## Files

| File | Change |
|---|---|
| src/cli/studio_theory.cpp (new), src/cli/studio_core.h, src/cli/studio_commands.cpp, src/cli/studio_core.cpp | commands, registration, options, exit codes |
| docs/lab/engineering/rounds/round6/contracts/theory-checkers.md (new) | reader contract |
| tests/r6/theory/cli/* (new), tests/cli/CMakeLists.txt, tests/core/CMakeLists.txt | tests, oracle |
| docs/lab/reference/cli/command-catalog.md, studio-action-audit.*, tests/cli/studio/audit/coverage-map.json | regenerated |

## Evidence

`.autonomy/evidence/MG-757/`: ctest log of the three named tests (command, exit code, log sha256, revision).

## Assumptions

- L1: the SMF carries no chord map, key, phrase ends or range profiles; export states them in `not_carried`.
- L2 (withdrawn 2026-12-06, red team B2): ranges are the product instrument ranges.
- L3: goldens for three songs; the oracle covers all 24 (keeps the committed golden set small).

## Known issues

- Analyze 2026-12-06 (spec, plan, tasks): 0 CRITICAL, 0 HIGH; FR coverage 10/10. MEDIUM M1: FR-008 read-only has no
  separate test task; covered by the catalog side effect `read` and the action audit (T011). MEDIUM M2: edge cases
  drum track, empty song and batch mode are not planted in T005-T009; the drum rule is exercised by the pop songs
  (which have drum tracks) in T009/T010; batch mode is covered by the shared studio runner. LOW L1: FR-010 is checked
  only on export output (T009); check and key output carry no paths by construction.

- The definitions reading refuses polyphonic tracks (`theory.voice_not_monophonic`); on pop songs the `voice` family
  is usually that refusal. This is the product behaviour, reported unchanged.

## Project Structure

```text
specs/757-mg-757-studio-theory-cli/ plan.md research.md data-model.md quickstart.md contracts/theory-cli.md
src/cli/studio_theory.cpp
tests/r6/theory/cli/
```

## Complexity Tracking

No constitution violation.

## Red-team revision (2026-12-06)

The blind red team (B1-B3, M1-M3, m1-m6) is dispositioned in `redteam-dispositions.md`. Reversible lead decisions:
schemas stay at version 1 (fields added, outcome values added; consumers read by name); a cadence classification is
outcome `classified`, never `findings`; `--humanize off` is a declaration checked against the input kind, not a
re-render; the test oracle (`theory_cli_oracle voices`) reads the adapter directly so export order is checked without
re-implementing it. L2 (full MIDI range) is withdrawn.
