# Implementation Plan: Proposal screen shows why a candidate cannot be applied (MG-3012)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`edit::CandidateStore` gains a read-only `check(id, current, token)` that runs reserve's checks in order (altered,
applied, reserved, sibling_approved, stale) and holds nothing; `reserve` calls it first, so the codes stay identical.
`orch::CandidateFlow` gains `applyCheck(id, actor)` returning `ApplyAnswer{applicable, code, reason}`: it runs Apply's
checks in Apply's order (person_only, re-read, unknown, legacy, orphan, chart patch recheck, then the store's check
against the head) and writes nothing. Apply keeps its own path (reserve, commit, confirm).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core generators (candidate_record), orchestration (candidate_flow, chart_patch), workspace service
**Storage**: none (read-only question)
**Testing**: Qt-free mg_core_tests program over the memory store
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: library
**Constraints**: Qt-free; one shared check list; nothing stored by asking; Apply codes unchanged
**Scale/Scope**: two headers, two sources, one test, registration

## Constitution Check

- Transactional changes and user approvals: Apply stays the only path to the song. PASS
- Locks and stale revisions refused: the same stale check, read-only. PASS
- Qt-free core; offline. PASS

## Project Structure

```text
include/midigenesis/generators/candidate_record.h        (CandidateStore::check)
src/generators/.../candidate_record.cpp                  (check; reserve calls it)
include/midigenesis/orchestration/candidate_flow.h       (ApplyAnswer, CandidateFlow::applyCheck)
src/orchestration/candidates/candidate_flow.cpp          (applyCheck)
tests/core_standalone/mg3012_apply_answer.cpp            (new)
tests/<area>/CMakeLists.txt                              (registration beside the candidate flow tests)
tests/governance/gate_core_step/core-step-dropped-tests.tsv (row)
```

## Complexity Tracking

None.
