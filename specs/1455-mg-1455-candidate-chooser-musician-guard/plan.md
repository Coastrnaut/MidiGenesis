# Implementation Plan: MG-1455 Quarantined candidates in the diagnostics inbox (CAP-0134)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three small changes in the Qt-free orchestration code:

1. **Bar with each failure, taken at check time** (`include/midigenesis/orchestration/result_ingestion.h`, `src/orchestration/result_ingestion.cpp`). `IngestIssue` gains `std::optional<int> bar` (1-based; `operator==` stays defaulted). A new pure helper `issueBar(const Composition& base, const Json& draft, const IngestIssue&) -> std::optional<int>` reuses the entry lookup of `issuePosition` (same `issueEntryNumber` kinds `/patch/add/`, `/patch/remove/`, `/patch/modify/`, `/findings/`): an added entry's `start` → `song.timeMap.positionAt(start).bar + 1`; a removed or modified entry's note `id` → that note's start in `base`; a finding's `bar` as given; anything else → none. `ingestRoleResult` and `ingestRoleResultJson` fill `bar` for every issue before returning a quarantined result (the draft is in hand there). `checkNotePatch` fills it from the patch the same way.
2. **Stored with the outcome** (`ingestionEventPayload` / internal `issuesJson`): each issue object adds `"bar"` when present and `"message"` (the fixed issue text, never model text, cut to 200 bytes). The schema stays `mg.task.result/1`: both fields are optional; old records simply lack them (FR-005). `src/orchestration/result_summaries.cpp` reads only `code` and is unchanged.
3. **Diagnostics list in the inbox** (`include/midigenesis/orchestration/approval_inbox.h`, `src/orchestration/approval_inbox.cpp`): `ApprovalInbox` gains `std::vector<DiagnosticEntry> diagnostics`. `buildApprovalInbox` reads each task's `kTaskResultEventKind` events (as `result_summaries.cpp` does); every outcome `quarantined` gives one entry with the task's role, region bars, provider profile, model label and mock flag (from the task record, as for `InboxItem`), and the failure lines (code, message or the code alone when missing, bar or none). `superseded` is true when a later `accepted` outcome or a stored candidate exists for the task. Sorted with the inbox's order (stage, whole song first then first bar, queue, time). Diagnostics entries are a distinct type, not `InboxItem`, so `ApprovalInboxActions::decide` cannot take one; in addition `decide` refuses an `InboxItem` whose `candidate` hash is empty for kind Patch (`orch.inbox.quarantined`), closing the path where a caller builds an item by hand from a diagnostics entry.

`ApprovalInbox::text()` prints a "Diagnostics" block after the items: `quarantined - <role> - bars a-b: <code> <message> (bar N | no bar)`.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core orchestration, workspace store · **Storage**: existing task events (no schema bump) · **Testing**: CTest standalone driver · **Target Platform**: Windows record, Linux/macOS dev · **Project Type**: core library · **Performance Goals**: inbox build reads each task's events once (already done for candidates) · **Constraints**: no provider calls; old records read unchanged · **Scale/Scope**: up to kMaxIngestIssues lines per entry

## Constitution Check

I PASS (Qt-free) · II offline, deterministic PASS · III no provider, mocks labelled PASS · IV stored records unchanged PASS · V one test with planted fault PASS · VI no metric rows PASS · VII fixed text only, never model text PASS. Post-design: PASS.

## Project Structure

```text
specs/1455-mg-1455-candidate-chooser-musician-guard/ plan.md research.md data-model.md quickstart.md contracts/diagnostics-inbox.md tasks.md
include/midigenesis/orchestration/result_ingestion.h   # IngestIssue::bar, issueBar
src/orchestration/result_ingestion.cpp                 # fill bar; payload bar + message
include/midigenesis/orchestration/approval_inbox.h     # DiagnosticEntry, DiagnosticLine, ApprovalInbox::diagnostics
src/orchestration/approval_inbox.cpp                   # read quarantined outcomes; decide refusal
tests/core_standalone/quarantine_diagnostics_check.cpp
tests/candidate_decisions.cmake                        # backlog.cap_0134.ac01_quarantine_failed_candidate_diagnost
```

## Complexity Tracking

None.
