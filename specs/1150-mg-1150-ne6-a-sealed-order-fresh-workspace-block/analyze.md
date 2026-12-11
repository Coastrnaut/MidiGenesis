# Specification Analysis Report: MG-1150

Run 2026-12-10 after /speckit-tasks over spec.md, plan.md (with research.md, data-model.md, contracts/ne6-cli.md,
quickstart.md), tasks.md and the constitution 2.3.0. CRITICAL and HIGH findings were resolved in the same commit as this
report; MEDIUM and LOW are listed with their disposition.

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | HIGH | spec.md US2 scenario 2 | "no byte of it appears in the new cell's inputs" differed from FR-004/SC-002/Clarification 3 (sha256 absent from the read list, old path not openable); untestable as worded | Resolved: scenario reworded to the FR-004 test |
| I2 | Inconsistency | HIGH | spec.md US2 Independent Test | "file access ... confined to its own workspace" claimed more than FR-004's stated limit (path confinement plus closing, not an OS sandbox; constitution VI) | Resolved: reworded to the FR-004 sense |
| C1 | Coverage | MEDIUM | spec SC-004, tasks T017 | invariant after every fixture was only asserted in the race (T016) | Resolved: T017 asserts the invariant after every case |
| F1 | Inconsistency | MEDIUM | tasks.md [P] markers | eight test tasks marked [P] edit the same file `ne6_test.cpp` | Resolved: [P] removed there; T014/T019 marked [P] (disjoint files) |
| U1 | Underspecification | MEDIUM | research D2, D7; tasks T002 | MG-1079 block-reservation surface and the MG-1127 spy/MG-1134 record surfaces are assumed (no predecessor spec folder for 1127/1134 yet) | Kept: T002 checks the MG-1079 surface before money tasks and routes gaps to the MG-1079 amendment window; implement waits for the predecessors |
| U2 | Underspecification | MEDIUM | research D9, tasks T018 | the "no second journal" source check is a heuristic (header and write-helper rules), not a proof | Kept: stated as a source and link check, matching US3 scenario 2's wording |
| N1 | Constitution | LOW | plan Constitution Check V | the agent does not build Debug (CLAUDE.md speed rules); the gate and CI keep Debug | Kept: project rule, not a violation |
| T1 | Terminology | LOW | spec header vs plan header | spec names branch `round8/specs-batch2`, plan `round8/specs-w1150` | Resolved 2026-12-10: spec and plan headers both name `round8/specs` |
| T2 | Terminology | LOW | spec "read list" vs data-model `reads` | same concept, two names | Kept: data-model field name of the spec's term |

## Coverage Summary

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 sealed hash, never a beside-file | yes | T008, T010 |
| FR-002 file order, blocks, resume | yes | T009, T011 |
| FR-003 new empty workspace, logged | yes | T012, T014 |
| FR-004 no cross-cell read, close, caches | yes | T013, T014, T015 |
| FR-005 journal only, no second journal | yes | T002, T018, T020 |
| FR-006 block-only mU, rule in journal, stop, release | yes | T017, T020 |
| FR-007 concurrent drivers | yes | T016 |
| FR-008 mock only, no key file | yes | T021, T022 |
| FR-009 quiet flag, protected roots | yes | T021, T022 |
| FR-010 micro-USD, overflow | yes | T019, T021 |
| FR-011 no secret or Q field in logs | yes | T015, T021 |
| SC-001 3 tampers | yes | T008 |
| SC-002 planted candidate, log fields | yes | T012, T013 |
| SC-003 5 kinds, race x20 | yes | T016, T017 |
| SC-004 one micro short, invariant | yes | T016, T017 |
| SC-005 existing tests unchanged | yes | T023 |

Constitution alignment: no MUST conflict after I2 (VI honest claims). Unmapped tasks: none (T001, T003-T007 setup;
T023-T024 evidence).

## Metrics

- Requirements: 11 FR + 5 SC = 16; tasks: 24; coverage 100%
- Ambiguity count: 2 (I1, I2, both resolved); duplication count: 0
- CRITICAL: 0; HIGH: 2 found, 2 resolved; MEDIUM: 4 (2 resolved, 2 kept); LOW: 3 (T1 resolved 2026-12-10, 2 kept)

## Next actions

Ready for /speckit-implement once MG-1079 FR-002 (amendment 003), MG-1127, MG-1134 and MG-1027 are reported done.
Checklists remain 100% ticked (the I1/I2 edits only align US2 wording with FR-004).
