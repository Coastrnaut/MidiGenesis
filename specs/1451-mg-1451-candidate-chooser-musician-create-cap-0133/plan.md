# Implementation Plan: MG-1451 Candidate chooser, musician: create (CAP-0133)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free chooser service, `include/midigenesis/orchestration/scoped_candidates.h` + `src/orchestration/candidates/scoped_candidates.cpp`, beside `reimport_candidate.h` (MG-1452):

- **Scoped alternatives** (AC-1): `scopedAlternatives(service, ids, request, at)`. Steps: read main (`service.snapshot("main")`); validate scope and N (1..8); for k = 0..N-1 copy the composition and call `edit::regenerateRegion(copy, spec)` (`include/midigenesis/generators/edit.h`) with `spec.tracks`, `startBar/endBar`, `seed = request.seed + k` and `strategy = alternate engine` for a track scope; verify with `edit::checkScopedResult(before, after, scope)` (MG-1059: everything outside the scope unchanged; a failure refuses the whole request, nothing stored); commit `after` on a new draft branch `choose/<scope>-<k>` named with `freeDraftBranchName` (`include/midigenesis/orchestration/reimport_candidate.h`, MG-1452); record it as a stored candidate of one chooser task (`SessionService::create` + `addTask` in `include/midigenesis/orchestration/session_service.h`, then `storeStagedCandidate` in `include/midigenesis/orchestration/candidate_store.h` with a `StagedCandidateCheck` built from the base and the new version, as `ingestToolRun` does in `include/midigenesis/orchestration/result_ingestion.h`); metric changes from `compareCandidates(service, record, "")` (`include/midigenesis/orchestration/approval_inbox.h`, `MetricDelta`). Duplicates: equal `edit` canonical note hash to an earlier alternative → `duplicateOf`.
- **Reject**: existing candidate decision path (inbox reject); the plan only asserts main is byte-identical after it.
- **Restyle** (AC-2, proposed part B): `restyleCandidate(service, ids, request, at)`: melody track = first track with `TrackRole::Lead` (`include/midigenesis/core/score.h`), refused `cand.restyle.no_melody` when none; regenerate every other unlocked track over the whole song with `RegenSpec::strategy` set from the style's engine for the track's role; verify the melody notes and `Composition::sections` byte-identical; locked tracks are skipped and listed.

Phrase scope: one track, bars inside one section (`Composition::sections`, `startBar`/`bars`); crossing → `cand.choose.phrase`.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (generators, orchestration, workspace); no Qt · **Storage**: draft branches and stored candidates (existing) · **Testing**: CTest, offline engines only · **Target Platform**: Windows x64 record, Linux/macOS dev · **Project Type**: Qt-free core service · **Performance Goals**: N ≤ 8 regenerations of a bar range · **Constraints**: main never moves; outside-scope byte identity; no new metric · **Scale/Scope**: one song, ≤ 8 candidates per request

## Constitution Check

- I: no toolchain change. PASS · II: deterministic from recorded seeds, offline. PASS · III: no provider. PASS · IV: SMF bytes of main unchanged; candidates validated. PASS · V: two CTest tests with planted faults. PASS · VI: metric changes are measures, no quality score, no registry row. PASS · VII: no content leaves the machine. PASS

Post-design: PASS.

## Project Structure

```text
specs/1451-mg-1451-candidate-chooser-musician-create-cap-0133/ plan.md research.md data-model.md quickstart.md contracts/scoped-candidates.md tasks.md
include/midigenesis/orchestration/scoped_candidates.h
src/orchestration/candidates/scoped_candidates.cpp
(src/CMakeLists.txt picks new sources up by GLOB_RECURSE: re-run the configure preset after adding the file)
tests/core_standalone/scoped_candidates_check.cpp
tests/candidate_comparison.cmake          # core.candidate.scoped_regeneration, core.candidate.restyle_keeps_melody
```

**Structure Decision**: one new header/source pair next to `reimport_candidate`, registered where MG-1452's tests are.

## Complexity Tracking

None.

## Notes

- Split proposal: AC-1 here; AC-2 restyle as MG-1451 part B (separate id from the lead); studio chooser panel to the studio window slot.
- New diagnostics: `cand.choose.count`, `cand.choose.scope`, `cand.choose.phrase`, `cand.choose.engine`, `cand.restyle.no_melody`; regenerate the interface index if indexed.
