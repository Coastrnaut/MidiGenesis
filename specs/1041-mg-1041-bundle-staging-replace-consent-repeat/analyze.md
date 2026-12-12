# Analysis: MG-1041 (spec, plan, tasks)

Run 2026-12-09 through `/speckit-analyze`. Read-only pass; this file records the findings and how each was handled.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | spec US2-5, FR-007; tasks T011 | On Windows a read-only folder attribute does not stop file creation, so "read-only parent" cannot be produced reliably in a test. | Accepted: T011 simulates the write failure with the existing `failAfterFile` hook (expected `bundle.io`, staging of this call removed); a real permission case is optional and skipped with a printed reason if the platform cannot produce it. |
| C1 | Coverage | MEDIUM | Clarifications Q2; tasks T008 | The library batch export and the album export now get `bundle.exists` when a folder already exists; their callers may have relied on silent replacement. | Accepted: T008 checks both callers; if one re-exports into the same folder by design it gets an explicit replace choice and the change is reported to the lead. |
| I1 | Inconsistency | LOW | Clarifications Q5 | `generation_settings.json` is listed both as byte-identical and as having build-dependent fields. | Accepted as intended: identical on one build, different across builds; the `identity` text says so. |
| D1 | Dependency | LOW | plan Constraints; tasks header | `mainwindow.cpp` is shared with MG-1077 (S19). | Accepted: the edit stays inside `exportBundleTo`; noted for the lead. |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 unique staging | T005, T009 |
| FR-002 refuse without replace | T004, T005, T009 |
| FR-003 swap and restore | T004, T005, T009 |
| FR-004 CLI and Studio consent | T006, T007 |
| FR-005 safe names, `..` refused | T010, T011 |
| FR-006 identity | T012, T013 |
| FR-007 hand-typed outcomes | T002, T009, T011, T013 |
| FR-008 error codes | T004, T005 |
| SC-001..SC-004 | T009, T011, T013, T015 |

Metrics: 8 FR, 4 SC, 16 tasks, coverage 100%, 0 ambiguities left open, 0 duplicates, 0 critical.
Constitution: no conflict (core stays Qt-free; no silent destructive action; test-first).

Next: implement only after the lead reports MG-1025 and MG-1040 done (S17 order).

## Amendment 001 (run 2026-12-12)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I2 | Inconsistency | LOW | spec SC-001; FR-009 | Putting a bundle back renames a folder without a replace choice, while SC-001 counts 0 folders changed without one. | Accepted as intended: the folder gets its own name back and no byte in it changes; SC-006 covers the ambiguous cases. |
| I3 | Inconsistency | LOW | spec FR-001, FR-003 | FR-001 forbids deleting a folder the call did not create, FR-003 removes the old bundle. | Accepted: FR-003 is the one exception and needs the replace choice; amendment 001 adds no deletion. |
| U2 | Underspecification | MEDIUM | spec FR-011 | The lock is per user and machine (and per logon session on Windows), so it does not stop an export by another user or computer. | Stated in FR-011 and plan step 9: there the renames cannot mix or lose a bundle, but one of the two exports can fail. |
| C2 | Coverage | MEDIUM | spec FR-013; task T025 | No automatic test presses the Studio's export after a real stop. | Accepted: the library function behind it is tested (T027); the Studio part is one call and text. Named as a remaining risk. |
| C3 | Coverage | MEDIUM | ledger acceptance "preview lists renderer, soundfont and versions" | Added to the MG-1041 record by the full review; no requirement or task of this spec covers it. | Reported to the lead; outside the two gaps of this amendment. |

| Requirement | Tasks |
|-------------|-------|
| FR-009 put back | T022, T023, T027 |
| FR-010 ambiguous folders | T022, T027 |
| FR-011 one lock | T022, T023, T027 |
| FR-012 one revision | T028 |
| FR-013 Studio | T025, T026 |
| SC-005, SC-006 | T027, T032 |

Metrics: 13 FR, 6 SC, 32 tasks, coverage 100%, 0 open ambiguities, 0 duplicates, 0 critical. Constitution: no conflict.

## Amendment 002 (run 2026-12-12)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I4 | Inconsistency | LOW | spec US1-5; FR-015 | US1-5 says the Studio asks when the target exists; FR-015 makes it refuse without asking for a folder that is not a bundle. | FR-015 is the narrower rule and names the exception. |
| C4 | Coverage | LOW | amendment 002 Limits | `--dry-run` does not make the check. | Stated as a limit; nothing is written in a dry run. |

FR-014: T034, T038. FR-015 and SC-007: T039 to T042. Metrics: 15 FR, 7 SC, 43 tasks, coverage 100%, 0 critical.
