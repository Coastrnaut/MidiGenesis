# Specification Analysis Report: MG-3517

Run on 2026-12-12 over spec.md, plan.md and tasks.md. Fixes were made at once.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| A1 | Ambiguity | MEDIUM | spec FR-003 | When does `song status` give the list? | When a song was made (a draft revision exists) |
| A2 | Accuracy | MEDIUM | contract | "Nobody looks at the drums" would be wrong, the analysts do | The reasons name who may propose (R3) |

FR-001, FR-002: T001, T002. FR-003: T003, T004. FR-004: T005, T006. FR-005, SC-003: T001. SC-001, SC-002: T001.
Constitution: no conflict. Coverage 100%, critical 0. Next: implement.

## Run of its own (2026-12-13)

The first version of these files was written directly; clarify, checklist, analyze and converge were run afterwards, on the finished code. Amendment 001 is included.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| A3 | Inconsistency | MEDIUM | spec Edge Cases, contract, `songSpecialists` | A planned role whose turn never came was called "run" | A-001, task A002 |
| A4 | Coverage | MEDIUM | FR-003 | No test looked at `specialists` of the two commands | task A004 |
| A5 | Coverage | LOW | FR-004 | No test read the guides | task A005 |
| A6 | Coverage | LOW | FR-005, SC-003 | The test counted the 13 roles and did not compare their order | task A003 |

Tests for each half of every MUST:

| Requirement | Half | Test |
|---|---|---|
| FR-001 | all four listed, run or not run | `ai.song_specialists_said` |
| FR-001 | a reason for each that did not run | `ai.song_specialists_said` |
| FR-002 | follows the roles of the session | `ai.song_specialists_said` (harmony specialist put into the session) |
| FR-002 | follows the skipped roles | `ai.song_specialists_said` |
| FR-003 | final message of the studio | `gui.ai_song_flow` |
| FR-003 | `song create` from generate on, not before | missing, added with A004 (`song_flow_check`) |
| FR-003 | `song status` when a song was made, not before | missing, added with A004 (`song_flow_check`) |
| FR-004 | role list | `test_role_catalog_panel` (line for the harmony specialist, none for the melody specialist) |
| FR-004 | both guides | missing, added with A005 (`ai.song_specialists_said`) |
| FR-005 | notes and requests: the same roles in the same order, at most 32 requests | order: missing, added with A003; 32: `gui.ai_song_flow` |
| A-001 | started: "run"; never started: "not run" with the reason | missing, added with A003 |

Constitution: no conflict. Critical 0. All named tests are written and not run.

Convergence of this run: the code was read against FR-001 to FR-005, A-001, the scenarios and the edge cases after the gaps A3 to A6 were closed; nothing else is open. All tests named "missing" above are
written now. Compiled, not run.
