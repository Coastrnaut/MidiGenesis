# Implementation Plan: Proposal guard (MG-2166)

**Branch**: `feat/w1-g029-proposal-review` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Two new rules inside the one proposal check (`orch::checkNotePatch`, src/orchestration/result_ingestion.cpp), so the
preview (role-result ingestion) and every apply path that re-runs it (MG-365 `rebaseCandidate`, `mergeWithReads`;
MG-453 instruction patches; parallel roles) get them without further wiring:

1. `ingest.instrument_range`: an added note's pitch, or a modification's new pitch, outside the range of
   `theory::instrumentForTrack(track.role, track.program)` when its source is `RangeSource::Program` and the role is not
   Drums. Message: "pitch P (NAME) is outside INSTRUMENT LOW..HIGH (l..h)".
2. `ingest.duplicate_note`: after the candidate is built, a track holding two notes with equal start and pitch where at
   least one is added or modified by the patch. Message names the track, start tick and pitch.

AC-1 needs no product change (MG-365 `mergeWithReads`); its test is added. `ingest.duplicate` (id twice) and
`json.duplicate_key` (field twice) already exist and are tested under AC-3.

## Technical Context

**Language/Version**: C++20, Qt-free core (mg_core orchestration, theory)
**Testing**: new Qt-free check program `proposal_guard_check` (modes `dependency`, `range`, `duplicate`) registered as
`backlog.cap_0532.ac01_check_semantic_conflict_dependency`, `backlog.cap_0532.ac02_refuse_pitch_outside_instrument_rang`,
`backlog.cap_0532.ac03_refuse_proposal_duplicate_note_field`; existing result_ingestion, conflict_resolution and
orchestration checks rerun (SC-004).
**Constraints**: fixed messages only (no model text); no Qt; no change to accepted outputs of valid patches.

## Constitution Check

- II Local-first, deterministic core: pure functions in mg_core, no I/O. PASS
- V Proportionate verification: planted cases per rule plus the existing suites. PASS
- VI No unsupported claims: ranges are the catalogue's (MG-030/MG-3712), not tuned. PASS

## Project Structure

```text
src/orchestration/result_ingestion.cpp          # the two rules in checkNotePatch
tests/core_standalone/proposal_guard_check.cpp  # dependency | range | duplicate
tests/core/CMakeLists.txt                       # the three ledger test names
```

## Risk

Existing tests that add notes outside a catalogued program range or on top of identical notes would now be refused; the
targeted orchestration suites are run and any such fixture is listed in tasks.md with its reason.
