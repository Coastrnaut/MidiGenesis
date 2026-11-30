# Implementation Plan: MG-219 Critique iteration

**Branch**: `worktree-agent-ac14d72a933857341` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Adds `include/midigenesis/orchestration/critique_iteration.h` and the Qt-free `src/orchestration/critique_iteration.cpp`:

- **`iterateCritique(snapshot, options, cancel)`**: validates options; keeps a private `mgl::Project` candidate and a
  private snapshot built with `buildSnapshot`; per round: stop checks (cancel, time, provider budget, rounds), MG-216
  `critique` (provider ctx limited to the remaining calls/tokens), MG-217 `proposeRevisions` (offline, round seed),
  apply the first candidate with `mgl::applyTransaction` on a copy, MG-216 re-critique, accept/reject by the load rule,
  stagnation counter; records `IterationRound` entries with before/after measurements and content revisions.
- **`iterationProposal(snapshot, result, round)`**: combined MG-202 transaction (accepted ops up to `round`) authored by
  `revision_specialist`, dry-run to verify the recorded revision (`orch.iter.not_reproducible` otherwise).
- **`iterationResultToJson`**: deterministic report with the honest basis statement.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only (MG-216 critic, MG-217 revision, MG-202 state, MGL transactions).

**Storage**: none

**Testing**: QtTest `test_orch_iteration` with the MG-217 fixture (LEAD contour_arch, BASS; C major; A/B 4 bars):
independent oracle re-measures load with `critique` on the recorded projects; rounds bound; stagnation with a huge
margin; determinism; rollback proposals staged and approved reproduce recorded revisions; counting mock provider for
the call budget; cancellation; locked track untouched; bad options and bad rounds; a standalone step.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 8 rounds x (2 critiques + revision attempts); default 3 rounds

**Constraints**: deterministic offline; shared state untouched; bounded calls

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: offline default; provider optional and budgeted |
| III Modular engines, safe integrations | Pass: changes reach the score only as an MG-202 proposal approved by the user |
| IV MIDI correctness | Pass: MG-217 patches with the lock invariant |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-219/red-phase-build.log` |
| VI Honest quality | Pass: measured symbolic deltas only, basis statement, no listening claim |
| VII Provenance | Pass: S036 (internal critic validated against listeners, never self-certified), S063 (results are candidates for audition, not quality claims) per the register map |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/critique_iteration.h  # new
src/orchestration/critique_iteration.cpp                # new
tests/unit/test_orch_iteration.cpp                      # new
tests/core_standalone/orchestration_check.cpp           # + iteration step
docs/orchestration/critique-iteration.md                # new
docs/research/round2-musical-intelligence.md            # + MG-219 note
```

## Complexity Tracking

None.
