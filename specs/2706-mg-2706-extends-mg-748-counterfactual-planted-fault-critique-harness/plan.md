# Implementation Plan: MG-2706 counterfactual checks report

**Branch**: `feat/r7-g058-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2706-mg-2706-extends-mg-748-counterfactual-planted-fault-critique-harness/spec.md`

## Summary

An additive, Qt-free report (`mg.critique.counterfactual_checks/1`) beside the frozen MG-748 harness. It reuses the
MG-748 planting library (`plantCritiqueFault`), the frozen mapping table (`loadCritiqueMapping`) and the MG-748 arms
(`armFindings`, `scorePair`), and adds: a frozen expectation table with magnitude rows (AC1), class overlaps and
ambiguous mentions (AC1), an unchanged control pair (AC1), single-property mutations of the MG-084 prompt adherence
checker (AC2), a metric validation matrix and per-facet preservation rows (AC3), and a located melody audibility check
(AC4). MG-748 sources, its mapping text and its CLI output are not edited.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (analysis/critique_faults, analysis/metric_registry, analysis promptAdherence,
orchestration/critique_counterfactual)

**Storage**: N/A (the report is an in-memory JSON document)

**Testing**: CTest via `mg_core_tests mg2706_counterfactual_checks_check <acNN>`: backlog.r8_433.ac01..ac04

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: library (Qt-free core)

**Performance Goals**: one report on a repo fixture song in under 30 s Release (12 plantings x full metric set)

**Constraints**: offline, deterministic, 0 USD, no metric registry change, no generated-note change, Qt-free

**Scale/Scope**: 6 classes x 2 sizes, 6 arms, 3 mutations, one song per call

## Constitution Check

- I Native toolchains: plain C++20 in mg_core; no new tool or language. PASS
- II Local-first, offline, deterministic core: no provider, no network, no rng beyond the MG-748 seeded planting. PASS
- III Modular engines: a new unit beside MG-748; MG-748 unchanged. PASS
- IV Verified MIDI correctness: no MIDI writing; mutations act on copies. PASS
- V Proportionate verification: four targeted tests, each with a planted fault. PASS
- VI Honest quality claims: the report states its basis (sensitivity of checks, not musical judgement). PASS
- VII Provenance and license: synthetic and repo MGL fixtures only; no copied music. PASS
- Owner decision 325: no metric registry row, no CHART metric change, lock-r2 and Music folders untouched. PASS

## Design decisions

- D1 Expectation table: embedded JSON text (version 1) with sha256 constant, one row per (class, mapped metric):
  `direction` in {+1, -1, 0} (0 = either direction, used where the planting's effect on the normalized value has no
  fixed sign) and `min_change` 0.01 for every row. Loaded and hash-checked first; changed text refused with
  `counterfactual_checks.expectation_changed`.
- D2 Metric values: `computeAllMetrics(song)` normalized `value`, `unknown` -> null; one computation per song (original
  once, each faulted song once). Observed change = faulted - original, rounded to 6 decimals.
- D3 Overlaps: computed from the frozen mapping (pairs of classes, sorted, with shared metric ids). An arm's mention for
  class C is ambiguous when at least one counted finding uses a metric shared with another class; the pair row lists
  `ambiguous_with`.
- D4 Control: for each scored pair, `scorePair(bars, place, family, original, original)`; `control_mentioned` = the
  arm mentions the place on the unchanged song (equals MG-748 `persisted`, reported under its control meaning).
- D5 Mutations: brief = song's own tempo, key (from the MG-084 notes-only estimate when the song declares none, else
  declared) and metre; baseline must meet all three (else the row is `baseline_not_met`). Mutations on copies: tempo +20
  BPM on every tempo event; transpose pitched non-drum notes +6 (clamped 0..127); metre 4/4 <-> 3/4 on the first meter
  event (others to 4/4). Flipped = items whose `satisfied` differs from baseline. A test hook lets a checker function be
  injected so a planted checker reacting to two properties is caught.
- D6 Matrix/preservation: size 8 plantings; `moves_under_own` per (class, metric) |change| >= min_change;
  `also_moves_under` for each metric over all other scored classes; preservation for class C: metrics of every class D
  whose family shares no metric with C's family (deduplicated, excluding C's metrics), `preserved` = |change| <= 0.05.
- D7 Audibility: per bar (time map bars), melody tracks = role Lead or Melody; parts = other pitched non-drum tracks
  with the same program; ranges of notes sounding in the bar; masked when gap = max(mLow - pHigh, pLow - mHigh) < 3.
- D8 Public API: `orch::runCounterfactualChecks(song, options)`, `orch::briefCheckerMutations(song, checker)`,
  `orch::melodyAudibility(song)`; error codes as in the contract.

## Project Structure

### Documentation (this feature)

```text
specs/2706-mg-2706-extends-mg-748-counterfactual-planted-fault-critique-harness/
├── plan.md  research.md  data-model.md  quickstart.md  contracts/counterfactual-checks.md  tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/critique_counterfactual_checks.h   (new)
src/orchestration/critique_counterfactual_checks.cpp                 (new)
tests/core_standalone/mg2706_counterfactual_checks_check.cpp          (new)
tests/core/CMakeLists.txt                                              (4 test registrations)
tests/resources/generated/reference/interfaces/interface-index.json    (regenerated: new schema literal)
```

**Structure Decision**: single library unit beside MG-748 in src/orchestration; no CLI, MCP or GUI change.

## Complexity Tracking

None.
