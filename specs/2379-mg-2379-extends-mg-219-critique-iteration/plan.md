# Implementation Plan: MG-2379 critique iteration policies

**Branch**: `feat/r7-g058-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four opt-in policies on the MG-219 loop (`iterateCritique`) plus two helpers. The round decision moves into one pure
function `decideIterationRound` that the loop calls; with every policy off it returns the MG-219 decision and reason text
unchanged. Helpers: `iterationCollateralNotes` (notes changed outside the finding), `paretoNonDominated`,
`minimalCandidateRound`. JSON gains policy fields only when a policy is on.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (orchestration critique_iteration, independent_critic,
revision_specialist, mgl transaction JSON) · **Storage**: N/A · **Testing**: `mg_core_tests mg2379_iteration_policies_check
<ac>`: backlog.r8_106.ac01/ac02/ac03/ac05; test_orch_iteration unchanged · **Target Platform**: Windows x64, Linux,
macOS · **Project Type**: library · **Performance Goals**: loop cost unchanged (policies are counts over reports) ·
**Constraints**: offline, deterministic, defaults byte-identical, Qt-free · **Scale/Scope**: 1..8 rounds

## Constitution Check

I native toolchains PASS; II offline deterministic core PASS (fake providers only in tests); III modular, opt-in PASS;
IV MIDI correctness: patches stay MG-202 transactions with approval PASS; V proportionate tests with plants PASS;
VI honest claims: Pareto flag is a measured comparison, not a quality claim PASS; VII provenance PASS. Owner decision 325:
no metric change PASS.

## Design decisions

- D1 Options (IterationOptions): `maxCollateralNotes` (-1 off, 0..10000), `newFindingSeverity` (-1 off, 0..1),
  `keepObligations` (false), `recordPareto` (false); validated in validateIterationOptions.
- D2 Finding key: `metric|track|bar|bars`.
- D3 `decideIterationRound(before, after, beforeMeasure, afterMeasure, margin, policies, obligations, collateral)` returns
  {accepted, reason, newFindings, resolved}; order per FR-009; the MG-219 branch keeps its exact strings.
- D4 Collateral: compare notes by id between the project before and after the patch: added, removed or modified notes
  whose start (before or after) lies outside [barToTick(bar-1), barToTick(bar-1+bars)) or, for a track finding, on
  another track.
- D5 Obligations: when a round is accepted with the policy on, the keys present before and absent after are appended
  (round index) to `IterationResult::obligations`; later rounds pass the set to the decision.
- D6 Pareto: over the round's `rev.candidates` objectiveAfter maps (common keys, lower better).
- D7 Minimal candidate: earliest accepted round with round6(after.load) == round6(final.load); persistence test uses
  `transactionToJson` -> dump -> `loadTransactionJson` -> `detail::dryRun`/apply on the base project and compares
  `mgl::revisionOf` with the round's after.revision.
- D8 JSON: round `collateral` when bound on, `new_findings` when severity on, `pareto_non_dominated`/`pareto_compared`
  when recordPareto; result `obligations` [{finding, round}] when keepObligations.

## Project Structure

```text
include/midigenesis/orchestration/critique_iteration.h   (options, round/result fields, new functions)
src/orchestration/critique_iteration.cpp                 (decision function, loop wiring, helpers, JSON)
tests/core_standalone/mg2379_iteration_policies_check.cpp (new)
tests/core/CMakeLists.txt                                (4 registrations)
```

## Complexity Tracking

None.
