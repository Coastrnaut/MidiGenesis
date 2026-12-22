---
description: "Task list for MG-1455 Quarantined candidates in the diagnostics inbox"
---

# Tasks: MG-1455 Quarantined candidates in the diagnostics inbox (CAP-0134)

**Tests**: required by the ledger acceptance.

**Feature CTest regex**: `^backlog\.cap_0134\.ac01_quarantine_failed_candidate_diagnost$|^core\.(approval_inbox|result_summaries|result_ingestion)$`

**Planted faults** (inside the test driver only):
- F1 (ledger fault, quarantine step skipped): the driver stores the failing result as an ordinary candidate (as if ingestion had accepted it) and builds the inbox; the check that the result is absent from `items` and present in `diagnostics` must fail on that copy, proving the check is live.
- F2: the driver strips `bar` from a copy of the stored issue objects; the bar check must report the missing bars.
- F3: the driver hand-builds a Patch `InboxItem` from the diagnostics entry (no candidate hash) and calls `decide(... Approve ...)`; it must be refused with `orch.inbox.quarantined` and main's head token unchanged.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/quarantine_diagnostics_check.cpp printing `quarantine_diagnostics_check: OK`, modelled on tests/core_standalone/approval_inbox_check.cpp
- [ ] T002 Register `backlog.cap_0134.ac01_quarantine_failed_candidate_diagnost` in tests/candidate_decisions.cmake (mg_test_program mg_core_tests, link mg_core, PASS_REGULAR_EXPRESSION "quarantine_diagnostics_check: OK", TIMEOUT 300)

## Phase 2: Foundational

- [ ] T003 Add `std::optional<int> bar; // 1-based` to `IngestIssue` and declare `std::optional<int> issueBar(const Composition& base, const Json& draft, const IngestIssue& issue)` in include/midigenesis/orchestration/result_ingestion.h
- [ ] T004 Implement `issueBar` in src/orchestration/result_ingestion.cpp with the `issuePosition` entry lookup: added entry `start` → `timeMap.positionAt(start).bar + 1`; removed/modified entry `id` → that note's start bar in `base` + 1; finding `bar` as given (>= 1); otherwise none
- [ ] T005 Fill `bar` for every issue of a quarantined result in `ingestRoleResult`, `ingestRoleResultJson` and `checkNotePatch` (src/orchestration/result_ingestion.cpp)
- [ ] T006 In the internal `issuesJson` add `"bar"` when present and `"message"` cut to 200 bytes; schema stays `mg.task.result/1`

## Phase 3: User Story 1 - diagnostics list (P1)

**Goal**: quarantined results listed with bars, never approvable. **Independent test**: the backlog test above.

- [ ] T007 [US1] Add `DiagnosticLine {code, message, bar}` and `DiagnosticEntry {session, branch, task, taskKey, role, wholeSong, fromBar, toBar, providerProfile, model, mock, lines, superseded, recordedAt; text()}` and `ApprovalInbox::diagnostics` to include/midigenesis/orchestration/approval_inbox.h
- [ ] T008 [US1] In `buildApprovalInbox` (src/orchestration/approval_inbox.cpp) read each task's `kTaskResultEventKind` events; each `quarantined` outcome → one entry (message "" → code shown as text; no bar → "no bar"); `superseded` when a later accepted outcome or stored candidate exists; sort with the inbox order; unreadable payloads go to `notes`
- [ ] T009 [US1] `ApprovalInboxActions::decide`: a Patch item with an empty `candidate` → `orch.inbox.quarantined`, nothing written; `ApprovalInbox::text()` prints the Diagnostics block
- [ ] T010 [US1] Driver: fixture session with three tasks: one accepted candidate, one quarantined for an added note outside the bars (planted bar 9), one quarantined for invalid JSON; plus one hand-written old-format outcome record without `bar`/`message`; assert diagnostics hold the two plus the old one with correct bars / "no bar" / code text, items hold only the accepted candidate, mock label shown, superseded case after a later accepted result; faults F1-F3

## Phase 4: Polish

- [ ] T011 Run the feature regex through the test token; existing `core.approval_inbox`, `core.result_summaries` and `core.result_ingestion` pass unchanged (the new `bar` field joins `IngestIssue` equality: any expected-issue list there that now differs only by a bar is updated with the bar it should carry, never by dropping the field)
- [ ] T012 Studio display of the diagnostics list: split to the studio window slot (MG-1455 part 2, src/gui), not in this feature

## Dependencies

T001-T002, T003-T006 (in order), then T007-T010.

## Implementation Strategy

Single story; offline; no provider.
