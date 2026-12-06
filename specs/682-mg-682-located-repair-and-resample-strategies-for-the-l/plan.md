# Implementation Plan: Located repair and resample strategies for the loop

**Branch**: `feat/mg-682-735-mgl-quality` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/682-mg-682-located-repair-and-resample-strategies-for-the-l/spec.md`

## Summary

Two revision arms in the Qt-free orchestration module: `located_repair` (MGL transaction `regenerate_phrase` on the
located track and bars with seed base + round) and `resample` (MGL compile of the whole plan with seed base + round).
Each round is one evaluation; the arm records a per-round curve of the located constraint's distance, the MG-674 brief
re-check and, for located repair, the hash of every note outside the span before and after. A comparison helper refuses
records with different budgets or cases. Test `core.r6_revision_arms` runs both arms on scripted failed-constraint cases
built from R6-004 songs and their brief sidecars.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core: mgl (parseText, compile, Project, Transaction, applyTransaction, revisionOf,
buildTimeline), orchestration (MG-674 recheckBriefConstraints), analysis (AdherenceTargets, adherenceTargetsFromText),
core sha256Hex

**Storage**: none (records are returned as values and JSON)

**Testing**: CTest `core.r6_revision_arms` (mg_core_tests program `r6_revision_arms_check`, every preset)

**Target Platform**: Windows x64

**Project Type**: library + test

**Performance Goals**: the test (3 cases x 2 arms x 8 rounds, about 50 compiles) well under 300 s in Release

**Constraints**: Qt-free, offline (0 USD), deterministic, single-threaded; no compiler, engine or transaction change

**Scale/Scope**: 2 arms, 3 constraint kinds, round limit 1..8

## Constitution Check

- I toolchain PASS; II offline deterministic core PASS; III engines untouched (arms call the existing compile and
  transaction) PASS; IV MIDI correctness: the span hash covers every note field PASS; V test-first: the named test is
  written first PASS; VI honest claims: refused rounds count as evaluations, unused rounds are reported PASS; VII
  provenance: fixture songs only PASS. Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/revision_arms.h
src/orchestration/revision_arms.cpp
tests/r6/revision/revision_arms_check.cpp
tests/core/CMakeLists.txt   (registers core.r6_revision_arms)
```

## Design

Contract: [contracts/revision-arms.md](contracts/revision-arms.md). Data model: [data-model.md](data-model.md).

- `LocatedConstraint{track, fromBar, toBar, kind (max_pitch|min_pitch|note_count), bound, lo, hi}`; `distance(c, comp,
  timeline)`: pitch kinds count notes of the track with onset in [barStart(from), barStart(to+1)) beyond the bound;
  note_count = max(0, lo - n, n - hi).
- `ArmOptions{rounds (1..8), seedBase (default 1000), stopOnSatisfied (false), brief (optional AdherenceTargets),
  candidateHook (test only, may alter a candidate before the checks)}`; `validateArmOptions` refuses rounds outside 1..8.
- `runArm(arm, caseId, plan, constraint, options)`: initial project = compile(plan, seed 1); round r (1..rounds) seed =
  seedBase + r:
  - located_repair: copy the best project, apply `Transaction{revisionOf, {regenerate_phrase track from..to seed}}`;
    refusal -> round refused (`tx:<code>`); before the first round a dry run refuses the arm when the track does not play
    in the bars or has no engine (record `refused`, 0 rounds).
  - resample: compile(plan, seed); refusal -> round refused (`compile:<code>`).
  - checks in order: span hash (located only: sha256 over every note of other tracks and of the track outside the span,
    sorted, all fields; changed -> refused `span_leak`), brief re-check against the initial composition (refused ->
    `recheck_broken`), distance. Accept when not refused and distance < best distance.
  - stopOnSatisfied and distance 0 -> stop; `unusedRounds` = rounds - run.
- `ArmRecord::json()` (schema `midigenesis.r6.revision_arm.v1`): arm, case, budget, rounds_run, evaluations,
  unused_rounds, initial_distance, final_distance, satisfied, refused (arm-level reason), rounds[{index, seed,
  distance, satisfied, accepted, refusal, recheck, hash_before, hash_after}], curve [best distance after each round].
- `compareArms(a, b)`: error `revision.budget_mismatch` when budgets or evaluations differ, `revision.case_mismatch`
  when cases differ; else a JSON pair of curves.

## Assumptions

- Scripted cases: the first up to 3 R6-004 songs (tests/fixtures/r6/main/songs, sorted) with a pitched ENGINE track
  and section whose highest or lowest note differs between seed 1 and one of the round seeds 1001..1008; the
  max_pitch or min_pitch bound is the best extreme the round seeds reach, so the seed-1 realisation fails and the
  constraint is reachable at the budget; briefs are the sidecars `tests/fixtures/r6/main/sidecars/<song>.targets.json`.
  Finding (2026-12-06): only main-13 and main-15 (PAD, max_pitch) qualify; in the other 22 songs every pitched engine
  gives the same extremes for all nine seeds (seed-independent figures such as bass_octave and comp_block), so the test
  requires at least 2 cases. For E29 this means a new seed rarely changes a pitch extreme of the R6-004 songs; located
  repair and resample give the same curve on both cases (the region of a fresh compile with seed s equals the
  located repair with seed s).
- Seeds: initial realisation seed 1, round r seed base + r (default base 1000).
- The re-check compares each candidate with the initial realisation (the brief fields the song satisfied at the start).

## Known issues

- /speckit-analyze (2026-12-06): 0 critical, 0 high. Low: the span hash excludes the stable note id (a regenerated
  region may renumber ids; ids carry no music) - stated in the header and here; the brief-break plant moves the tempo 30 BPM
  (the MG-674 length field is measured from the section structure, so cutting notes does not break it), recorded in
  tasks T007 wording. Coverage: FR-001 T003/T004,
  FR-002 T004, FR-003 T004, FR-004 T003, FR-005 T004/T005/T007, FR-006 T003, FR-007 T005/T006, FR-008 T009/T010;
  SC-001..SC-004 T003, T005, T007, T003.
