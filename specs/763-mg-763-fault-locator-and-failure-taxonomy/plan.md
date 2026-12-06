# Implementation Plan: Fault locator and failure taxonomy

**Branch**: `feat/mg-763-768-auto-cli-mglfix` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/763-mg-763-fault-locator-and-failure-taxonomy/spec.md`

## Summary

A frozen taxonomy table (`mg-763/1`) and a `TaxonomyLocator` in mg_core orchestration. The locator implements the
MG-758 `FaultLocator` interface (it stays the loop's extension point) and adds `locateAll`, which maps every failed
check of a `LoopEvaluation` plus the song (for bar-level localisation) to `LocatedFault`s with a taxonomy code, a
location and a repair target, in the fixed repair order. `classifyStep` maps each failure step of a `LoopRun` (refusal
codes of MG-758, stop rules of MG-761) to a process code; `countFaults` returns counts per code. The loop writes the
code into each `locate` step's fault JSON (MG-762 records carry it). Album codes classify results of MG-695, MG-703,
MG-746 and MG-759; their inputs are the album reports, located to one track or one seam.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core: orchestration (AutonomyLoop, LoopEvaluation, LoopStep, FaultLocator, StopPolicy
rule names), analysis (melodyChordFitByTrack, harmonic settings, fault_suite.h answer-key types of MG-681,
evo::exactRecurrence of MG-671, album palette (MG-695), album motif map (MG-703), album duplicates (MG-746)),
composition time map. MG-759 relations: classified from its report JSON (read when present).

**Storage**: none (codes in the loop's step JSON, persisted by MG-762's log)

**Testing**: CTest `core.r6_auto_fault_locator` (answer key of tests/r6/faults/ and the mock scripts),
`core.r6_auto_failure_taxonomy` (table vs contract vs frozen hash; planted rename; unknown failure probe)

**Target Platform**: Windows x64 | **Project Type**: library + tests

**Performance Goals**: locator test under 300 s in Release (120 faulted songs realised once each)

**Constraints**: Qt-free, offline, deterministic, 0 USD, no credentials or transcripts; seam metrics only read (E29
held-out guards, never optimised; seam files untouched)

**Scale/Scope**: 24 codes; 120 seeded pairs; 9 process scripts plus one unknown probe

## Constitution Check

I toolchain PASS; II offline deterministic PASS; III loop interface kept, locator is a plug-in PASS; IV no MIDI change
PASS; V test-first (both tests written before the locator) PASS; VI honest counts (`unclassified` counted, never
dropped) PASS; VII no private data PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/autonomy_faults.h   (new: FailureCode table, FaultLocation, TaxonomyLocator, classifyStep, countFaults)
src/orchestration/autonomy_faults.cpp                 (new)
src/orchestration/autonomy_loop.cpp                   (default locator = TaxonomyLocator; locate step JSON carries code and location)
docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md (the frozen table, deliverable)
tests/r6/autonomy/faults/fault_locator_check.cpp      (core.r6_auto_fault_locator)
tests/r6/autonomy/faults/failure_taxonomy_check.cpp   (core.r6_auto_failure_taxonomy)
tests/r6/autonomy/faults/process-scripts/*.json       (mg.auto.mock_script/1, one per process fault)
tests/core/CMakeLists.txt
```

## Design

Contract: [contracts/failure-taxonomy.md](contracts/failure-taxonomy.md). Data model: [data-model.md](data-model.md).

1. Table: `failureCodes()` returns the 24 entries {code, family, meaning, location kind, repair target}; `taxonomyHash()`
   = sha256 of the canonical JSON of the table; the test pins it beside `kTaxonomyVersion = "mg-763/1"`.
2. Check -> code: `brief.tempo` -> tempo, `brief.metre` -> metre, `brief.key` -> key, `brief.length` -> length,
   `brief.sections` -> sections, `chord_fit.<track>` -> chord_fit, `located.NN` -> located, guard flagged -> recurrence,
   register collision (new detector over the bass track, the MG-681 class 2 definition) -> register_collision.
3. Localisation (bar-level, from the song): chord_fit -> the bar(s) of the track with the lowest chord-tone share
   (contiguous run of bars below the threshold); register_collision -> the first 2-bar window where at least two notes
   of a non-bass track sit at or below the bass's highest sounding note; sections -> the last bar of the section whose bar count
   is one short of the plan's (the removed bar); tempo -> the section whose bars carry a steady tempo drift; recurrence -> the run of
   bars on the top voice that exactly copy the bar before them (the 3 copies, not the source). Ties: earliest bar, then track name.
4. Order (FR-004): hard constraints (brief, chord_fit, located, register_collision, sections, tempo) before guards
   (recurrence, seam), then first bar, track, code. `locate()` returns the first repairable one (MG-758 interface).
5. Process: `classifyStep(step)`: `plan_refused:timeout` -> timeout, `plan_refused:*` -> provider_refusal,
   `plan_malformed:lint.*` -> lint_failure, `plan_malformed:*` -> malformed_reply, `lock`/`excluded`/`span_leak` ->
   lock_refusal, `repair_refused:ws.*stale*` -> stale_revision, `orch.recheck.broken` -> recheck_refusal,
   `orch.auto.loop.recurrence` -> recurrence (music), outcome `no_candidate` -> no_candidate, stop rule `budget_*` ->
   budget_stop; anything else with a refusal code -> `unclassified` (raw code kept).
6. Album: `classifyAlbum(report)` maps palette fails (MG-695) -> palette (album_track), duplicate flags (MG-746) ->
   duplicate (the later track of the pair), motif map coverage below chance (MG-703) -> motif_coverage (the track
   missing the motif), relation/seam band misses (MG-759) -> relation (album_seam, the adjacent pair).
7. `countFaults(run, located)` -> {code: count}; sum equals located faults plus classified failure steps.

## Assumptions

- The seeded-fault answer key (midigenesis.r6.fault_labels.v1) gives `track` (null for broken_section_count and
  tempo_drift), `bar` and `bar_last` (1-based) and `section` for every entry; exact match compares these four fields.
- Implementation of the album part waits for MG-703 and MG-746 on main (pipelined rule); the music and process parts
  do not depend on them.

## Known issues

- Analyze round 1 (2026-12-06): 2 HIGH fixed (US1-3 and US1-5 named locations that differ from the answer key:
  removed bar, 3 copies); round 2: 0 critical, 0 high, 1 low (FR-009 structural); coverage 9/9 FR, 5/5 SC.
- Implement (2026-12-06): the scan detectors (chord surprise threshold 0.2, register window rule, recurrence run) were
  calibrated on the 24-song fixture set and its answer key; there is no held-out set, so their accuracy on new songs is
  not measured here. Two recurrence entries (main-02, main-19) are located with an extension over unplanted exact
  repeats of the source bar (Clarifications 2026-12-06) and are reported as indistinguishable.
- T016 (2026-12-06): `ctest -R core.r6_auto_` 14/14 passed (MG-758/761/762/764 tests green with the taxonomy locator as
  default and the realise lint pass); pins check OK (census count 190 -> 192 from the merged main registries).

## Complexity Tracking

None.
