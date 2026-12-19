# Implementation Plan: Performance curve proposals (MG-2171)

**Branch**: `feat/w1-g029-proposal-review` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A second proposal kind for the MG-212 expression specialist. `proposePerformanceCurves(snapshot, request)` builds, for
one track and one plan section, up to three candidates (`ritardando`, `sustain_pedal`, `expression_swell`). Each is a
plan revision of the snapshot's MGL plan: `TEMPO <bpm> AT <bar>:<beat>` points appended to `tempos`, or one `PATCH` per
section bar range with `cc` directives on the track. Positions come from `mgl::buildTimeline(plan).tickToPosition`. Each
candidate is dry-run (`detail::planDryRun`, which compiles with the score's seed and checks the lock invariant); it is
offered only when every note of the result equals the current score's notes and the intended tempo points / controller
events are present. `performanceCurveProposal` turns a candidate into an MG-202 `ChangeRequest` (PlanRevision, author
`expression_specialist`), which the person stages and approves as every other role proposal.

## Technical Context

**Language/Version**: C++20, Qt-free core (mg_core orchestration, mgl)
**Testing**: new Qt-free check `performance_curves_check` registered as `backlog.cap_0535b.ac01_propose_tempo_pedal_cc_curves`;
existing expression specialist tests rerun (FR-009).
**Constraints**: deterministic, no provider, no randomness; locks refused; drums refused for pedal and swell.

## Constitution Check

- II Deterministic offline core: pure functions over the snapshot. PASS
- III Modular engines: added beside the existing shapes, which are unchanged. PASS
- IV MIDI correctness: tempo points as whole BPM through the time map; CC values 0..127. PASS
- V Proportionate verification: one check program covering every scenario. PASS

## Project Structure

```text
include/midigenesis/orchestration/expression_specialist.h  # PerfCurve, PerfCurveRequest, PerfCurveCandidate, PerfCurveResult, functions
src/orchestration/specialists/performance_curves.cpp       # proposePerformanceCurves, performanceCurveProposal
tests/core_standalone/performance_curves_check.cpp         # the ledger test
tests/core/CMakeLists.txt                                  # registration
```

## Design notes

- Ritardando: last N bars of the section; per beat k = 1..K (K beats), bpm_k = round(base x (1 - P/100 x k/K)); values
  equal to the previous are skipped; a TEMPO back to base at the next section's first beat when the section is not last.
  `base` = tempo in force at the start of the ritardando.
- Pedal: per bar b of the section, cc 64 127 at beat 1 and cc 64 0 at beat (numerator + 1/2) (half a beat before the end).
- Swell: beats j = 0..J-1 of the section, value = 64 + round(63 x j / (J - 1)) (J = 1: 127).
- One PATCH per section (bars from..to in MGL numbering) holding all cc ops, so the region rule is met.
