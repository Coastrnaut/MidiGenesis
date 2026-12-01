# Implementation Plan: MG-511 Comparison journey

**Branch**: `worktree-agent-ac3a196cae6b5c601` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A journey gate test on a real SQLite song file (`tests/workspace_qt/test_comparison_journey_sqlite.cpp`, links
mg_workspace_qt; no window, no provider):

1. Create the song (mgtest::modeSong), transcripts disabled, a guided session, two candidates of task `bass@s01`
   (mgtest::produceCandidate, mock-labelled).
2. Compare: `browseCandidates` (two undecided rows), `candidateNoteDiff` per candidate (one added note each),
   `compareCandidateMetrics` (two candidate columns + reference).
3. Listen (logical): `exporter::planAbSwitch` base -> candidate at a position: same tick both ways; no audio claim.
4. Prefer: `saveCandidateAnnotation` (two versions), `recordPreference` (first over second), save one view preference
   (`setViewPreference`).
5. Revise: `saveRevisionRequest` (offline, typed velocity edit on the preferred candidate) + `applyOfflineRevision` ->
   child candidate; parent unchanged.
6. Rank: `rankTaskVariants` with the preference weight; capture its fingerprint.
7. Decide: `keepAsAlternative` (MG-507) of the preferred; `previewSelection` + `acceptSelection` (MG-508) of the child's
   region into main; `rejectCandidate` (MG-509) of the other; `exportCandidate` (MG-510) of the alternative into a
   temporary folder.
8. Capture the fingerprint, close the store, reopen (normal) and compare everything; reopen read-only and compare again;
   every write refused read-only; attempts for the session empty throughout.

Divergence notes (docs + evidence): MG-497..506 panels remain undocked in the Studio 2.0 shell; the A/B audition
controller is not wired to MainWindow's transport; the candidate decisions window is reachable from the Edit menu only.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt Test + mg_workspace_qt (SQLite) for the file reopen
**Primary Dependencies**: MG-497/498/500/502..506 (merged), MG-507..510, session fixture
**Storage**: real SQLite file in a QTemporaryDir; no migration
**Testing**: `test_comparison_journey_sqlite`; Qt-free part of the fingerprint helpers reused only inside the test
**Constraints**: no provider, no window, no listening claims; transcripts disabled

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first | Pass: offline only |
| V Test-first | Pass: red build first (journey test references a fingerprint helper not yet present) |
| VI Honest | Pass: mock-labelled candidates; A/B is a logical plan check; divergences recorded |
| Studio 2.0 | Pass: restart without transcripts; nothing sent on reopen; person-only decisions |

Post-design re-check: pass.

## Project Structure

```text
tests/workspace_qt/test_comparison_journey_sqlite.cpp, tests/candidate_decisions.cmake (Qt block)
include/midigenesis/orchestration/comparison_journey.h, src/orchestration/comparison_journey.cpp (Qt-free fingerprint of
  candidates, decisions, preferences and records: reusable by the lead's later gates and by the core check)
tests/core_standalone/comparison_journey_check.cpp (memory store variant: fingerprint equality after service reopen)
docs/round3/research/mg-511-comparison-journey.md (S906), docs/round3/comparison-journey.md (journey + divergences)
```

## Thread and transaction boundaries

Each step is one service call (its own transaction); the fingerprint uses read snapshots. Close = destroying the service
and store; reopen = new store on the same file.

## Fixture and oracle

Oracle = `JourneyFingerprint` captured before closing: per candidate (record hash -> record bytes hash, patch bytes hash,
candidate version envelope hash), decision rows (kind|base|result|actor|rationale), branch records, browser rows
(record|status|baseMoved), annotation history per candidate, active preferences and resets, revision request views,
rejection dispositions, alternative origins, view preference, attempt count. Compared with `==` after reopen.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Fingerprint module in core | Same oracle for the core check and the SQLite test; lead can reuse in later gates | Ad-hoc comparisons in each test |
