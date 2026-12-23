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
