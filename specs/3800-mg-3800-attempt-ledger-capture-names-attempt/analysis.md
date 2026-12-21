# Analysis: MG-3800

Run on 2026-12-21, after the tasks and before the code.

| Finding | Severity | Done |
|---|---|---|
| T004 did not say that the message (first difference, both values) is checked | medium | added to T004 |
| The edge case "root of a drive" has no test, because a test would have to write to such a root | low | accepted; the comparison with an empty folder name refuses it, since a capture's `run` is never empty |

Coverage: FR-001 and FR-003 T002, T004; FR-002 T004, T005; FR-004 T006, T007; FR-005 T004, T006; FR-006 T004; FR-007 T008.
SC-001 and SC-002 T009, SC-003 T003, T008. No conflict with the constitution, no duplicate requirement, no open question.
