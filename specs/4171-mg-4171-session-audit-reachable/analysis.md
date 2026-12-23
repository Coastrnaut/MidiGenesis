# Analysis: MG-4171 part A (2026-12-22, by reading main at 9562ff2ffb)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Conflict | HIGH | spec FR-003, US2; tests/qt/test_audit_replay.cpp:63,114 | Setting the flag for request redaction contradicts MG-180's meaning ("a replay may not reproduce the original") and the replay test, whose prompt holds a name and a path and asserts the flag false. | Flag covers what a replay serves (answer text, tool calls); request redaction shows by its markers. Spec, plan, research R3, data model, contract, tasks updated; recorded as a reversible lead decision for the reader. |
| A2 | Coverage | MEDIUM | plan test regex, quickstart | SC-004 names test_audit_replay and the studio provider CLI check, but the regex ran test_audit only. | Regex `^(test_audit|test_audit_replay|r6_studio_provider_check)$`. |
| A3 | Format | LOW | tasks.md | Task ids out of execution order (T008 before T007). | Renumbered T007..T009. |
| A4 | Underspecified | LOW | spec FR-002 | Tool result content can be a JSON document; redaction is applied to it as text. | None needed: FR-002 says "redacted the same way"; noted. |

Constitution: II (Qt-free core) and VII (privacy) met by design; V owed run is T009. No critical issue.

## Coverage

| Requirement | Tasks | Notes |
|-------------|-------|-------|
| FR-001 | T002, T003, T004 | |
| FR-002 | T003, T004 | |
| FR-003 | T005, T006 | after A1 |
| FR-004 | T007 | holds today |
| FR-005 | T008 | hashes built from req and r, untouched |
| FR-006 | T008 | no field or version change |
| FR-007 | T002 | core file only |
| SC-001 | T004 | |
| SC-002 | T006 | |
| SC-003 | T007 | |
| SC-004 | T008, T009 | |

Requirements 11, tasks 9, coverage 100%, ambiguities 0 open, duplicates 0, critical 0.

## Converge (2026-12-22, by reading branch head 1c2acba81e; nothing built or run)

Outcome: converged; tasks.md unchanged. The only open task is T009, the owed run in the shared build.

| Item | Met by | Test |
|------|--------|------|
| AC-1 (decision by reading) | spec.md "AC-1 decision" with file:line references | reading only |
| AC-3 / FR-001 tool inputs redacted, keys and non-strings kept | src/ai/consent/audit.cpp:55-67 (redactJson), 413-418 | tests/unit/test_audit.cpp:284 toolCallsAreRedactedLikeText |
| FR-002 request tool calls and results, with error mark | src/ai/consent/audit.cpp:71-78 | test_audit.cpp:284 (t1 lines) |
| AC-3 / FR-003 flag covers what a replay serves | src/ai/consent/audit.cpp:421; replay reports it at 458 | test_audit.cpp:329 flagCoversWhatAReplayServes |
| AC-4 / FR-004 nothing kept without the switch | src/ai/consent/audit.cpp:407 (transcript only under the switch) | test_audit.cpp:359 nothingKeptWithoutTranscript |
| FR-005 hashes over what was sent | src/ai/consent/audit.cpp:392-393, 401 (req and r, not the redacted copy) | test_audit.cpp:320 |
| FR-006 fields and version unchanged | include/midigenesis/ai/audit.h:31, 53 untouched | existing jsonRoundTripAndVersionGuard |
| FR-007 Qt-free, no network | change is in mg_core only (audit.cpp, audit.h) | configure-time mg_core guard |
| SC-001 | as FR-001/FR-002 | test_audit.cpp:284 holdsNoPlanted on input, request and serialised audit |
| SC-002 (4 cases) | as FR-003 | test_audit.cpp:329 records 0-3 |
| SC-003 | as FR-004 | test_audit.cpp:359 |
| SC-004 | T008 re-read in tasks.md | test_audit, test_audit_replay:114, test_mg3474_redaction_parity, r6_studio_provider_check:227 |
| US1 AS1-AS3, US2 AS1-AS4, US3 AS1 | as above | the three new cases |

Owed: T009, regex `^(test_audit|test_audit_replay|test_mg3474_redaction_parity|r6_studio_provider_check)$`.
User's way: none in this part (no product code reaches the recorder with the transcript on); MG-4207 brings the way.
