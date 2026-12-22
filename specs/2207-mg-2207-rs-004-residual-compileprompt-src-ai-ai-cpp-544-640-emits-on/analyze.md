# Specification Analysis Report: MG-2207

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| C1 | Coverage | MEDIUM | contracts/unsupported-words.md, tasks.md T002 | The planted fault ran as a separate mode that no registered test runs, so the gate would not show that the fault is caught. | Applied: the `unsupported` mode also runs every case against the planted (empty) notice and fails unless each case with words is reported; one test proves both (contract and T002 updated). |
| U1 | Underspecification | LOW | spec.md Scenario 1 | The example words must really be unsupported by today's compiler. | T002 checks the example as written; if the compiler reads one of the words, the example is corrected in the test and the spec before the gate (no FR changes). |
| I1 | Inconsistency | LOW | data-model.md vs FR-002 | "trailing `#` after a letter" vs "ends a note name". | Same rule; wording kept, data-model is the precise form. |

**Coverage Summary**

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001..FR-004 | yes | T002, T004, T005 |
| FR-005 | yes | T004, T005 |
| FR-006 | yes | T006 |
| FR-007, FR-010, SC-003 | yes | T005, T006, T007 (no stored output touched) |
| FR-008 | yes | T005 (mg_core) |
| FR-009, SC-001, SC-002 | yes | T002, T003, T007 |
| FR-011 | yes | T002, T005 |

**Constitution alignment**: no issues (offline, Qt-free core, deterministic, honest verification).

**Metrics**: 11 FR, 3 SC, 8 tasks, coverage 100%, ambiguities 0 open, duplications 0, critical 0.

**Next action**: proceed to /speckit-implement.
