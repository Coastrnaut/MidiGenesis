# Specification Analysis Report: MG-2788

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T003, T005 | SessionControls refuses pause before a recorded run start (MG-459); the tasks do not say the rig starts the run first | Start the run (guided session: plan approval, then start) in the rig before T003/T005 |
| C1 | Coverage | LOW | spec.md FR-007 | No task names FR-007 by id; it is met when the check adds no send path and T010 only fixes an existing path | Note FR-007 in T010's fix rule (no new send path) |
| C2 | Coverage | LOW | spec.md SC-004 | 0 keys and 0 connections follow from the rig (mock sender, no provider); no explicit task | Keep the rig free of any provider and key (T001) |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T002, T003, T005 | three outcomes |
| FR-002 | yes | T002, T003, T005 | pending decision kept |
| FR-003 | yes | T004 | dispatch refused |
| FR-004 | yes | T002 (PauseControl), T003, T005 (SessionControls) | both paths |
| FR-005 | yes | T001, T007, T008, T010 | check and planted fault |
| FR-006 | yes | T001 (branch head in snapshot) | nothing existing changes |
| FR-007 | partial | T010 | see C1 |
| SC-001 | yes | T002, T003, T005 | 3 of 3 |
| SC-002 | yes | T002, T003, T005 | |
| SC-003 | yes | T007 | |
| SC-004 | implicit | T001 | see C2 |

**Constitution Alignment Issues:** none (Qt-free core, offline, no automatic resend, mocks not evidence, musical work kept).

**Unmapped Tasks:** none (T009 is the governance row for T008).

**Metrics:** Requirements 11 (7 FR, 4 SC); Tasks 10; Coverage 100% (FR-007 and SC-004 implicit); Ambiguity 0; Duplication 0;
Critical 0.

## Next Actions

No critical or high issues: proceed to `/speckit-implement`, applying U1 (start the run in the rig) and keeping FR-007 in mind
for any fix.
