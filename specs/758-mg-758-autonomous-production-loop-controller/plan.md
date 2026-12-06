# Implementation Plan: Autonomous production loop controller

**Branch**: `feat/mg-758-764-auto-loop` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/758-mg-758-autonomous-production-loop-controller/spec.md`

## Summary

A new Qt-free `mg::orch::AutonomyLoop` (orchestration module) runs a bounded check-driven loop for one started
autonomous session (MG-369) on its draft branch: plan (frozen MGL text, or the deterministic mock provider's plan reply
after `AutonomousMode::admit`) -> realise (MGL compile at the run seed) -> check (R6-007 brief fields through the
MG-668 instrument rules, chord fit per track, the brief's located constraints, R6-012 exact recurrence against the
declared ceiling, R6-014 seam report as recorded descriptors) -> stage iteration 0 -> per iteration: stop policy ->
locate -> repair (R6-037 located repair through the MGL `regenerate_phrase` transaction; resample arm: whole-plan
compile; mock-script repairs: the mock provider's revised plan) -> check -> full re-check against the current draft
(R6-017 gate for the brief fields plus every other previously satisfied hard check) -> recurrence guard -> select ->
stage on the draft with a stage checkpoint. Locator, selector and stop policy are small virtual interfaces with the
defaults of the spec (first failed repairable check in lexicographic order of check id, greedy lexicographic best,
8 iterations); MG-761/762/763/764 replace them. The run returns an ordered, timestamp-free step record and the
outcome. Five authored mock scripts (JSON) live under tests/r6/autonomy/scripts/ with their expected outcome and step
sequence.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core only: orchestration (AutonomousMode, SessionService, recheckBriefConstraints,
LocatedConstraint/constraintDistance/spanHash of MG-682), mgl (parseText, compile, Project, applyTransaction,
revisionOf, buildTimeline), analysis (AdherenceTargets, adherenceTargetsFromText, instrumentPlanFromMgl,
scoreVsTargets, melodyChordFitByTrack, harmonicSettingsFrom, seamReport), evolution (exactRecurrence of MG-671),
workspace (WorkspaceService, DocumentBridge, checkpoint, snapshot), ai (ModelProvider, ScriptedModelProvider for the mock)

**Storage**: the session's draft branch (one revision plus one stage checkpoint per staged song); the step record is
returned in memory (MG-762 makes it a durable hash-chained log)

**Testing**: CTest `core.r6_auto_loop`, `core.r6_auto_loop_draft_only`, `core.r6_auto_loop_recheck`,
`core.r6_auto_loop_mock_scripts` (programs of mg_core_tests over a memory workspace store; every preset)

**Target Platform**: Windows x64

**Project Type**: library + tests + JSON fixtures

**Performance Goals**: each test under 120 s in Release (a frozen-song run is at most 9 compiles or transactions)

**Constraints**: Qt-free, network-free, 0 USD, deterministic (no timestamps or ids in the step record), single-threaded

**Scale/Scope**: one session per run, at most 64 iterations (default 8), 7 outcomes

## Constitution Check

- I native toolchain: C++20 in mg_core, CMake test registration only. PASS
- II offline deterministic core: no provider other than the mock fixture, no network, seeds recorded, no clock in the
  step record. PASS
- III modular engines: engines, compiler, transactions and the MG-369/MG-674/MG-682 behaviour are reused, not
  changed (one backward-compatible admission parameter, below). PASS
- IV MIDI correctness: located repair keeps every note outside its span (MG-682 span hash re-checked per repair). PASS
- V test-first: the four named tests are written before the loop and fail without it. PASS
- VI honest claims: outcomes name what happened; mock and offline-engine results are labelled `mock`/`offline`, never
  model results. PASS
- VII provenance/privacy: fixtures are the frozen R6-004 songs and authored scripts; records hold no credentials,
  transcripts or user paths. PASS
- Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/autonomy_loop.h      (new: public API, interfaces, records)
src/orchestration/autonomy_loop.cpp                    (new)
include/midigenesis/orchestration/autonomous_mode.h    (admit gains `pendingRequests`, default 0)
src/orchestration/autonomous_mode.cpp
tests/r6/autonomy/scripts/*.json                       (new: 5 authored mock scripts)
tests/r6/autonomy/loop/auto_loop_common.h              (new: shared fixture)
tests/r6/autonomy/loop/auto_loop_check.cpp             (core.r6_auto_loop)
tests/r6/autonomy/loop/auto_loop_draft_only_check.cpp  (core.r6_auto_loop_draft_only)
tests/r6/autonomy/loop/auto_loop_recheck_check.cpp     (core.r6_auto_loop_recheck)
tests/r6/autonomy/loop/auto_loop_mock_scripts_check.cpp (core.r6_auto_loop_mock_scripts)
tests/core/CMakeLists.txt                              (registers the four tests)
```

## Design

Contract: [contracts/autonomy-loop.md](contracts/autonomy-loop.md). Data model: [data-model.md](data-model.md).

1. Preconditions (FR-001): the session loads, its mode is autonomous (`orch.auto.mode`), it has a start record and no
   stop on the current start version (`orch.auto.not_started`, `orch.auto.limit`), its branch is a draft branch
   (`orch.auto.loop.not_draft`); options validate (`orch.auto.loop.options`: iterations 1..64, a provider must be a
   mock, plan text or provider exactly one, ceiling 0..1). Nothing is written before these pass.
2. Plan (step `plan`): frozen text -> parse; provider -> `admit(session, 0, runRequests)` (refused -> outcome
   `not_admitted`, code recorded), then one request (fixed system text, the brief summary as the user turn); a refusal
   or failed reply -> `plan_refused`; a reply that does not parse or compile -> `plan_malformed` with the first
   diagnostic code. The brief is the given targets, else the plan's declarations (instrumentPlanFromMgl).
3. Realise (step `realise`): compile at `seed`; evaluation (step `check`):
   - `brief.<field>` for tempo, metre, key, length, sections from scoreVsTargets (pass true/false; not stated -> not a
     check); distance = |margin|, sections = count difference + 1 when failed. Plan faults: tempo, metre, length,
     sections and key are reported but not repairable (key: realised from notes, not attributable to one track).
   - `chord_fit.<track>` per pitched track with notes when the song has a chord map: satisfied when chord-tone time >=
     0.5 (the instrument's uncalibrated threshold), distance = threshold - value; located to the track's bars from its
     first to its last onset; repairable.
   - `located.<nn>` for each located constraint of the brief (MG-682 kinds), distance = constraintDistance; repairable.
   - guard `recurrence`: exact recurrence (MG-671) > ceiling flags the song (no ceiling: never flagged); `seams`: the
     song-level seam values (MG-756) recorded, never gating.
4. Stage iteration 0 (step `stage`): the realisation is written to the draft (DocumentBridge on the draft, label
   `auto loop iteration 0`) and a stage checkpoint is taken; the main head token is read before and after the run.
5. Iteration i = 1..: the session is re-read (not active -> `not_admitted`, code `orch.session.paused|closed`); stop policy first (default: i > maxIterations -> `max_iterations`); if no hard check fails ->
   `satisfied`; locator (default: first failed repairable check by id; none -> `plan_faults_only`) (step `locate`);
   lock/exclusion check against the draft head (track locked, a locked section overlapping the bars, a locked note of
   the track in the span, track excluded) -> step `repair` refused `lock`/`excluded`, iteration counts; repair (step
   `repair`): located repair = transaction `regenerate_phrase(track, from..to, seed + i)` on the current project, span
   hash checked (leak -> refused `span_leak`); resample = compile(plan, seed + i); provider repair = admit + request,
   reply parsed and compiled at seed + i (refusal/failure -> `no_candidate`); a refused transaction -> `repair_refused`
   with its code.
6. Candidate check (step `check`), re-check (step `recheck`): R6-017 recheckBriefConstraints(brief, current, cand)
   plus every hard check satisfied on the current song and failed on the candidate -> refused `orch.recheck.broken`
   listing the checks; recurrence guard flagged -> refused `orch.auto.loop.recurrence`.
7. Select (step `select`): default greedy compares (satisfiedHard desc, failedDistance asc, 6-decimal rounding) and
   keeps the current song on ties or worse (`not_better`); selected -> stage (step `stage`).
8. End (step `stop`, reason = outcome). The run never calls promote; the main head token before/after is part of the
   record.

## Traceability

| Acceptance item | Test | Evidence |
|---|---|---|
| Frozen-song loop runs, located repair, outcomes satisfied / plan_faults_only / max_iterations, refused preconditions, same-seed identity | `core.r6_auto_loop` | ctest log; `.autonomy/evidence/MG-758/auto-loop-transcripts.jsonl` |
| Main head unchanged, writes only on the draft, no promotion | `core.r6_auto_loop_draft_only` | ctest log |
| Breaking repair refused by the re-check and logged, regressing repair not selected, recurrence guard | `core.r6_auto_loop_recheck` | ctest log |
| Five scripts end in their documented outcome and step sequence, admission refusal, same-seed identity of every script | `core.r6_auto_loop_mock_scripts` | ctest log; transcripts jsonl |

## Assumptions

- Relation to critique_iteration (MG-219): reuse its round record idea and rollback (a refused or unselected candidate
  leaves the current song as it was); the new loop adds brief-level checks, located repair and selection around it and
  leaves MG-219 behaviour unchanged (MG-219 code is not called: its findings are median-relative, C06-R4).
- Staging is a draft revision plus a stage checkpoint (the MG-368 stage checkpoint rule); the MG-363 candidate-record
  route is for role-task results and is not used (reversible lead decision).
- Mock requests are admitted by `AutonomousMode::admit` with a new defaulted parameter `pendingRequests` (the run's
  mock requests so far): mock fixture requests are not journaled (the MG-340 journal records real dispatches and
  their task lifecycle); a refusal still records the durable `auto.stopped` event. Reversible lead decision.
- Seeds: iteration 0 uses `seed`; iteration i uses `seed + i` (as MG-682's seed base + round).
- Engine faults (chord fit) use the revision specialist's mechanism (planned engine re-run over the window with a new
  seed) through the same `regenerate_phrase` transaction; the specialist's critic-driven finding selection is not used.
- Draft revision identity = `mgl::revisionOf(plan, score)`; workspace tokens carry ids and times and are compared only
  for main.

## Known issues

- Zero outbound connections has no own test: the loop is in mg_core, which has no network code (governance.qt_free_core and the mg_core link check); the provider is a mock only.
- The core-release build and tests run in the lead's gate (B6: agents never build windows-msvc-core*).
- analyze round 1: F1 (HIGH, mid-run pause) fixed; C1, D1 (MEDIUM) recorded here; A1 (LOW) fixed.

- Chord-fit location spans the track's first-to-last onset bars; a track muted in a middle section makes the
  transaction refuse (`repair_refused`); MG-763 refines the locator.
- A person editing the draft during a run makes the next stage fail as stale (typed error, run returns the error).

## Complexity Tracking

None.
