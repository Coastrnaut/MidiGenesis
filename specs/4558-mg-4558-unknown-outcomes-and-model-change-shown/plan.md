# Implementation Plan: Unknown outcomes and model changes shown before a send (MG-4558)

**Branch**: `spec/t1-parts` (part M) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Wire two built but unused pieces: the status bar indicator takes the open song folder's uncertain count and uses `connectionStatusText(status, n)`; the
composer session (and the workbench run) calls `announceRoleModelChanges` before its first send and shows and records the lines.

## Technical Context

**Language/Version**: C++20; core pieces in mg_core (connection_status.cpp, role_model_change.cpp), wiring in Qt (src/gui).
**Dependencies**: none new. **Storage**: the session record gains the shown lines (existing record, new optional field).
**Testing**: `backlog.mg_4558.ac01` (indicator, offscreen, journal fixture), `backlog.mg_4558.ac02` (test_composer_session, MockRemote).
**Constraints**: no resend, no new question, compact status bar text unchanged.

## Constitution Check

- Consent and money: the person sees uncertain requests and model changes before a send; nothing is resent. PASS. Qt-free core untouched except callers. PASS.

## Design

1. `ConnectionStatusIndicator` gains `setUncertainCount(std::size_t)`; `apply` uses `connectionStatusText(machine_.status(), uncertain_)`
   (src/gui/connection_status_indicator.cpp:40); the compact cut (MG-536) keeps the state only.
2. `ai_connection_wiring.cpp:53` feeds the count from the open folder's provider usage (`ProviderUsage::uncertainAttempts`, provider_budget.cpp:252) at folder
   open, after each settle action and at each connection change.
3. Composer session start (src/gui/composer_session.cpp, the start path near :640): before the coordinator's first send, call
   `orch::announceRoleModelChanges(roles, proposals, configured)`; join their `text` into the status shown at Start; write them to the session record
   (`modelChanges` list).
4. The workbench run does the same in its run summary line (its start path; file named in tasks).

## Code places (from the spec's gap)

`uncertainRequestsNote` and `connectionStatusText(status, n)` (src/ai/provider/connection_status.cpp:113-120): the two-argument form has no caller; the indicator
uses the one-argument form (src/gui/connection_status_indicator.cpp:40). The count: `ProviderUsage::uncertainAttempts` (src/workspace/provider_budget.cpp:252),
printed only by cost_token_view.cpp:145. The journal marks attempts uncertain at src/workspace/request_journal.cpp:373-385. `announceRoleModelChanges`
(include/midigenesis/orchestration/role_model_change.h:47-50, src/orchestration/role_model_change.cpp:43) has no caller; it compares profile and model only
(:56), and `RoleConfiguration` has no mock flag, so a mock-only switch gives no line (spec Edge Cases). The revision panel's own comparison:
src/gui/revision_request_panel.cpp:205-220. The workbench run's line is tested by `backlog.mg_4558.ac03` (new).

## Same place, other ids

MG-536, MG-494, MG-4207, MG-4535, MG-4554; revision panel gate (src/gui/revision_request_panel.cpp:205-220) unchanged.

## Project Structure

```text
src/gui/connection_status_indicator.cpp (+ .h), src/gui/ai_connection_wiring.cpp   count shown
src/gui/composer_session.cpp (+ .h)                                              announce before first send
the workbench run's start file in src/gui                                        same lines
tests/gui/ (indicator test), tests/gui/test_composer_session.cpp, tests/qt/CMakeLists.txt   backlog.mg_4558.ac01|ac02
```

## Complexity Tracking

None.
