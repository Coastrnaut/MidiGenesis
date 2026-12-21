# Analysis: MG-3797

Run on 2026-12-20, after the tasks and before the code.

| Finding | Severity | Done |
|---|---|---|
| T006 named a folder, not a file | medium | file named |
| The regression run of SC-003 left out the level tests | medium | added to quickstart.md |
| The guide edit was missing from the plan's file list | low | listed |

Coverage: FR-001 to FR-005 T003, T004; FR-006 and FR-007 T005; FR-008 T007. SC-001 and SC-002 T008, SC-003 T007.
No conflict with the constitution, no duplicate requirement, no open question.

## Fail checks (2026-12-21)

Each change was made, the program built and the test run; then the change was undone. Nothing of this was committed.

| Changed | Result |
|---|---|
| The window does not end an open tour when it closes | `ac02_reopen_no_key_prompt_no_tour` failed: "the studio was closed while the tour was open". This was the state before T004 |
| The start screen offers the tour in every state | the same test failed: "the tour was refused" |
| Opening a project file looks up the stored key | `ac03_no_request_on_any_route` failed at "project file" with one unexpected entry |
| The planted request is not made | `ac03_no_request_on_any_route` failed at the planted request: the expected count was missing |

Converge (2026-12-21): one gap found: the project file check always had a song folder open. T009 added and done.
