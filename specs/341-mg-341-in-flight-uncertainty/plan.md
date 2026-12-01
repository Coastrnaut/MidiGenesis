# Implementation Plan: MG-341 In-flight uncertainty

**Branch**: `worktree-agent-a1c82768e324ac8e8` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Extend the Qt-free `RequestJournal` with outcome classification (`classifyOutcome`), `recordIncomplete` (dispatched ->
failed + response_state incomplete), journal response-state updates on receipt/failure, `pendingDecisions()` (items with
outcome, billable, reservation, offered choices and a plain explanation) and `resolve()` (person-only; Send, Retry with
acknowledgement for billable, Abandon; retry creates the linked new intent in the same transaction). No migration: the
0005 columns already exist. Crash tests: after kill-after-send and kill-after-intent, reopen -> recover -> list ->
resolve, counting requests in the stand-in request log.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (journal, store), mg_workspace_qt for crash tests
**Storage**: request_journal (migration 0005): response_state, resolution, resolved_by
**Testing**: `core.workspace_inflight_standalone` (memory: classification matrix, incomplete, choices, refusals,
person-only, acknowledgement, retry linkage, abandon budget effect, idempotent refusal of second resolve);
`test_workspace_crash` (two more slots on real files with the child process)
**Constraints**: no automatic sends; Qt-free; no UI in this feature

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass |
| III Modular | Pass: UI consumes the pending-decision model later |
| IV Bounded input | Pass: codes and labels bounded |
| V Test-first | Pass: red phase logged |
| VI Honest | Pass: no exactly-once claim; possible charges stated; process kill only |
| VII Privacy | Pass: no bodies; actor labels only |
| Studio 2.0 human control | Pass: person-only explicit choices; no silent resend |

Post-design re-check: pass.

## Interfaces

```cpp
enum class Outcome { NeverSent, InFlight, Unknown, ResponseIncomplete, Committed, Failed, Cancelled };
std::string_view outcomeName(Outcome);  // never_sent | in_flight | unknown | response_incomplete | committed | failed | cancelled
Outcome classifyOutcome(const AttemptRecord&, const std::optional<JournalEntry>&, bool hasCandidate);
struct PendingDecision { AttemptRecord attempt; Outcome outcome; bool billable; std::vector<Resolution> choices; std::string explanation; };
struct ResolveOptions { bool acknowledgePossibleDuplicateCharge = false; std::optional<std::string> newRequestDigest;
                        std::optional<std::int64_t> reserveMicros; std::optional<std::int64_t> budgetLimitMicros; };
struct ResolveResult { Resolution resolution; AttemptId attempt; std::optional<AttemptId> retryAttempt; EventId event; };
Status RequestJournal::recordIncomplete(const AttemptId&, const std::string& code, const Usage&);
Result<std::vector<PendingDecision>> RequestJournal::pendingDecisions(std::size_t limit);
Result<ResolveResult> RequestJournal::resolve(const AttemptId&, Resolution, const Actor&, const ResolveOptions& = {});
```
Errors: `ws.journal.not_permitted`, `ws.journal.confirmation`, `ws.journal.choice`, `ws.journal.state`,
`ws.journal.budget`, `ws.journal.not_found`, `ws.service.read_only`.

## Thread and transaction boundaries

Every journal call runs on the thread that owns the store (the MG-324 writer thread in the app; the test thread in
tests). `recordIncomplete` and `resolve` are single write transactions (BEGIN IMMEDIATE); `pendingDecisions` is a read
snapshot and never writes. Re-checks (state, resolution) happen inside the write transaction, so two concurrent resolves
cannot both succeed. No network call happens anywhere in the journal.

## Project Structure

```text
include/midigenesis/workspace/request_journal.h; src/workspace/request_journal.cpp
tests/core_standalone/workspace_inflight_check.cpp (new); tests/workspace_qt/test_workspace_crash.cpp; tests/CMakeLists.txt
docs/round3/research/mg-341-in-flight-uncertainty.md; source S557 (Claude streaming messages), reused S556, S084
```
