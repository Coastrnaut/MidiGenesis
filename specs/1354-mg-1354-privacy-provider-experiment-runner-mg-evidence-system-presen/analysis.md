# Specification Analysis Report: MG-1354

| ID | Category | Severity | Location(s) | Summary | Recommendation / fix |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks.md T011; plan Testing | The writer test depends on the mock bench accepting `--checkpoint` and on the second run reusing the checkpoint file. Checked: `makeCheckpoint` (tests/tools/real_validation.cpp:1738) has no mock restriction; the settings line must match, so the second run must use identical options. | Fixed: T011 says the two runs use byte-identical options and the same `--checkpoint` file, and a settings-mismatch exit 2 fails the test with that message. |
| I1 | Inconsistency | LOW | spec FR-009 vs data-model presented cell | FR-009 says the report holds "labels, counts and amounts only", but each presented cell carries `arm`, `prompt` id and `seed`. These are identifiers (the prompt id is a set id, not prompt text). | Fixed: FR-009 names identifiers (arm, prompt id, seed) as allowed. |
| C1 | Coverage | LOW | spec SC-001 | SC-001 asks for 0 cells with `model_verified` true "of any planted run"; T007 covers local, claude and mock but not the replay folders. | Fixed: T010 also asserts `model_verified` false on the replay/old folders. |

**Coverage summary**

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T006 |
| FR-002 | T006, T007 |
| FR-003 | T006, T007 |
| FR-004 | T008, T011 |
| FR-005 | T009, T010 |
| FR-006 | T009, T010 |
| FR-007 | T009, T010 |
| FR-008 | T009, T010 |
| FR-009 | T002 (reads only the folder), T007 |
| FR-010 | T005, T011 |
| SC-001..SC-004 | T007, T010, T011 |

**Constitution alignment**: no conflict (presenter offline and Qt-free; writer change only inside operator runs; mock
labelled; nothing labelled verified; no resend).

**Unmapped tasks**: T001, T012, T013 (setup and polish).

**Metrics**: 10 requirements, 4 success criteria, 13 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

Next action: ready for implement by a build agent.
