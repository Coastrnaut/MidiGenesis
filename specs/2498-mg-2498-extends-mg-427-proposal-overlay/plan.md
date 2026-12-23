# Implementation Plan: Walk and accept changes one by one (MG-2498)

**Branch**: `feat/r7-g136-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A pure walk over a stored candidate's note patch: `startChangeWalk` loads the candidate (hash-verified) and makes one
step per operation, ordered by bar, beat, track and operation, labelled with a non-colour cue. `decide`, `next` and
`previous` are pure. `applyChangeWalk` refuses undecided, empty and non-person walks, then either approves the exact
candidate (all accepted; MG-329 `approveCandidate`) or revalidates the accepted sub-patch on the base with the MG-362
checks and commits it through the person's `DocumentBridge::approve` against the proposal's base token and branch
(stale and branch refusals come from the bridge and service, before anything is written).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core candidate store (MG-363/MG-329), result ingestion checks (MG-362), document bridge
(MG-382 branch guard)
**Storage**: the song workspace; the walk itself is not stored
**Testing**: `mg_core_tests` program `change_walk_check` (`backlog.r8_225.ac01`); unchanged MG-427 overlay
(`pianoroll.proposal*`) and MG-498 checks
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library addition in mg_core
**Constraints**: person only; nothing written on refusal; candidate never changed; no Qt, network or provider
**Scale/Scope**: one new header, one new source, one check program

## Constitution Check

- Qt-free, offline core: PASS. Transactional changes and user approval (one compare-and-commit, stale refusal): PASS.
- Locks enforced (revalidation and the service): PASS. Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/change_walk.h   (new)
src/orchestration/change_walk.cpp                 (new; picked up by the src glob)
tests/core_standalone/change_walk_check.cpp       (new)
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
