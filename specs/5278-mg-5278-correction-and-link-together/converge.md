# Converge, 2026-12-28 (by the author)

Converged: no work is missing in the code. T013 (Windows and Linux) is the lead's gate.

| Requirement | Where |
|---|---|
| FR-001 | `writeRecord` calls `alsoInTransaction` before the commit; `storeCorrectionCandidate` writes the link there |
| FR-002, SC-001, SC-002 | case eachWriteFailsOnce: three commits, each fails once; the panel's case pressedAgainAfterAFailedWrite |
| FR-003, SC-003 | `existingChild`; case olderUnlinkedChildGetsItsLink, with the same and with other words |
| FR-004, SC-003 | `requestOfUnlinked`; case otherCandidatesAreNoCorrection |
| FR-005 | `openRequest`; cases openRequestIsReused, revisionsKeepTheirOwnRequest |
| FR-006 | links are read and written under one write lock; cases twoWindowsStoreTheSameChild, twoWindowsLinkTheSameOlderChild, storedAlthoughAFailureWasReported |
| FR-007, SC-004 | the same three events with the same content in the same order; core.inline_correction and core.revision_request unchanged |
| FR-008 | the changed files: candidate store, inline correction, tests |

**Two windows (FR-006), added after the outside reading:** the test puts a store of its own in front of the memory store. It lets the second window store the whole correction just before the first one's last write. An earlier version of this page said that no test could force this moment; that was wrong. Red on `6ce317f03b`: there a correction needs a third write, and the older child is refused.

**Kept runs:** [red-6ce317f03b.txt](red-6ce317f03b.txt), [green-macos.txt](green-macos.txt), [green-suites-2e084f4631.txt](green-suites-2e084f4631.txt).

Checked: 8 requirements, 4 criteria, 9 scenarios, 14 tasks. Findings: 0.
