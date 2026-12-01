# Implementation Plan: MG-475 Agent result summaries

**Branch**: `475-mg-475-agent-result-summaries` (worktree branch `worktree-agent-aa230ad7124b2003a`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/475-mg-475-agent-result-summaries/spec.md`

## Summary

Qt-free `include/midigenesis/orchestration/result_summaries.h` / `src/orchestration/result_summaries.cpp` and an
undocked Qt `ResultSummaryPanel`.

`buildResultSummary(song, sessions, session)`:
- loads the session; newest patch decision per candidate record (`sessionDecisions`);
- per task in queue order: `listCandidates` (records with provenance, versions, patch hash); `candidate.rebased`
  events (`eventsFor`: record -> successor and checked version); `conflictRecords`; `staleLabels`; the task's
  cancellation transition (state cancelled, last transition reason); `task.result` events (summarized / quarantined
  with issue codes); recorded summary (`candidateRationale`);
- outcome precedence (FR-002) and the reason text exactly from the record (FR-003), with "also ..." for other records;
- lines grouped by role in order of first appearance; counts per outcome; `text()` with counts, lines, result
  outcomes and notes. Stores nothing.
`verifyArtifacts(song, summary)`: loads every referenced candidate record (`loadCandidate`, all hashes verified) and
returns the number verified or the first failure (proof of FR-005).

`ResultSummaryPanel` (src/gui): counts label, table (Role, Task, Outcome as a word, Reason, Artifact), full text,
status.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-363 `listCandidates`, `loadCandidate`; MG-367 `sessionDecisions`; MG-365 events
(`kCandidateRebasedEvent`, `kConflictSchema`) and `conflictRecords`; MG-364 `staleLabels`; MG-359 task history; MG-362
task.result payload; MG-455 `candidateRationale`, heading and disclaimer.

**Storage**: none; no migration.

**Testing**: `core.result_summaries` (Qt-free, guided mode fixture): plan approved, foundation run; bass@s01 candidate
approved ("keep the low note"); bass@s02 candidate rejected ("too busy"); expression@s03 candidate rebased after a
manual edit (original withdrawn: superseded, successor waiting); rhythm@s01 candidate labelled stale (withdrawn:
stale); rhythm@s02 candidate recorded as a conflict (withdrawn: conflict); orchestration@s01 candidate whose task the
person cancels (MG-357 queued -> cancelled with reason "not needed"; withdrawn: task cancelled with that reason); a quarantined task.result; a recorded summary under its heading; counts exact;
every artifact verifies; record and event counts unchanged; text oracle; "no reason recorded"; no reasoning claims;
reopen identical; read-only works; damaged event note; 64-task timing smoke. `test_result_summary_panel` (offscreen).

**Constraints**: Qt-free core, no network, no transcripts.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass. |
| VI Honest claims (no invented reasons, mocks labelled) | Pass: reasons copied from records; "no reason recorded" otherwise. |
| VII Provenance | Pass: S854 registered. |
| Studio 2.0 (preserve rejected candidates; no private reasoning) | Pass: nothing deleted or rewritten; summaries labelled. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/result_summaries.h, src/orchestration/result_summaries.cpp
src/gui/result_summary_panel.{h,cpp}
tests/core_standalone/result_summaries_check.cpp, tests/agent_insight.cmake, tests/gui/test_result_summary_panel.cpp
docs/round3/research/mg-475-agent-result-summaries.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Read only; each existing service call uses its own snapshot.

## Divergence note

MG-473's handoff view lists the same candidates per task with their decisions; MG-475 adds the withdrawn causes and the
plain-text session summary. The lead may share one candidate-outcome helper later.

## Complexity Tracking

None.
