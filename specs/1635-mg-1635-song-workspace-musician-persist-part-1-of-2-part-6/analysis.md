# Analysis: Rebuilding the song library keeps a damaged list

Read-only check of spec, plan and tasks on 2026-12-13.

| Requirement | Tasks |
|---|---|
| FR-001 | T002 |
| FR-002 | T001, T002, T003 |
| FR-003 | T001, T002, T003 |
| FR-004 | T001, T002, T003 |
| FR-005 | T002, T003 |
| FR-006 | T002 |

| Finding | Severity | Result |
|---|---|---|
| Songs outside the given folders cannot be listed | low | The clarification bounds the promise and the command says it. |

Coverage 6 of 6 requirements. No constitution conflict. No open critical finding.

## Second analysis (2026-12-13, this feature alone)

| Finding | Severity | Result |
|---|---|---|
| FR-001 says "every library command"; the test read only `list` | medium | `resolve`, `forget` and `opened` added to the test. |

Every requirement has a task. No constitution conflict. No open critical finding.

Checked again after the code was written (2026-12-13).

Converge: every requirement is met by the code. Tried by hand: a cut library file is reported, kept byte for byte and rebuilt; with a write-protected library file the error names the copy (FR-007). FR-007 has no automated test, because write protection works differently on each system.
The automated tests are written and compiled, not run.

Older ticks read again: all confirmed. FR-007 is confirmed by hand on Windows only.
