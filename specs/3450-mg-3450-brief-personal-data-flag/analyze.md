# Specification Analysis Report: MG-3450

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-010; tasks T006/T007 | The default dialog's Escape = Cancel and accessible name are built (T006) but no test task checks them | T007 also checks the default box: accessible name, Cancel is default and Escape button |
| C2 | Coverage | LOW | spec SC-005 | SC-005 names "the scan out" as a planted fault; T009 plants only the check out | T009 adds planted mode `noscan` (prepare leaves the review empty) that must make the refusal case fail |
| U1 | Underspecification | LOW | spec FR-001 phone rule | "7 or more digits" does not say whether tempo/bar numbers ("bars 1-16", "104 BPM") count | Digits counted across a run of digits and separators only; a run of fewer than 7 digits is never a phone; clean fixtures include tempos, bar ranges and years |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 scan kinds | yes | T001, T003, T004 |
| FR-002 finding fields | yes | T002, T003 |
| FR-003 question, default Cancel | yes | T006, T007 |
| FR-004 choices | yes | T006, T007, T004 |
| FR-005 binding and refusal | yes | T008, T009 |
| FR-006 clean unchanged | yes | T004, T007, T012 (test_proof_e_gui) |
| FR-007 / FR-007a records | yes | T004, T008, T010 |
| FR-008 no resend or switch | yes | T008 (refusal sends nothing; nothing retried) |
| FR-009 local | yes | T003 (no I/O in the module) |
| FR-010 keyboard | yes | T006, T007 (after C1) |
| SC-001..SC-005 | yes | T004, T007, T009, T010 |

**Constitution Alignment Issues**: none (Qt-free core, no network, no model, honest limitation stated).

**Unmapped Tasks**: none (T011/T012 are polish).

**Metrics**: 12 requirements (FR-001..FR-010 with FR-007a), 5 success criteria, 12 tasks, coverage 100%, ambiguity 1,
duplication 0, critical 0.

**Next Actions**: no critical issue; C1, C2 and U1 are folded into T007, T009 and T003 before implement.
