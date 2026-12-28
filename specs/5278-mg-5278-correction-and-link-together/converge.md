# Converge, 2026-12-28 (by the author)

Converged: no work is missing in the code. T013 (Windows and Linux) is the lead's gate.

| Requirement | Where |
|---|---|
| FR-001 | `writeRecord` calls `alsoInTransaction` before the commit; `storeCorrectionCandidate` writes the link there |
| FR-002, SC-001, SC-002 | case eachWriteFailsOnce: three commits, each fails once; the panel's case pressedAgainAfterAFailedWrite |
| FR-003, SC-003 | `existingChild`; case olderUnlinkedChildGetsItsLink, with the same and with other words |
| FR-004, SC-003 | `requestOfUnlinked`; case otherCandidatesAreNoCorrection |
| FR-005 | `openRequest`; cases openRequestIsReused, revisionsKeepTheirOwnRequest |
| FR-006 | links are read and written under one write lock; case storedAlthoughAFailureWasReported |
| FR-007, SC-004 | the same three events with the same content in the same order; core.inline_correction and core.revision_request unchanged |
| FR-008 | the changed files: candidate store, inline correction, tests |

**Not tested:** two windows that store the same child at the same moment (FR-006). The code looks again after such a store; no test can force that moment without a change of the program. This was checked by reading only.

Checked: 8 requirements, 4 criteria, 7 scenarios, 13 tasks. Findings: 0.
