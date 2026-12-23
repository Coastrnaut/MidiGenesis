# Analysis: MG-4218 (spec, plan, tasks)

| ID | Category | Severity | Location | Finding | Fix |
|---|---|---|---|---|---|
| I1 | Inconsistency | MEDIUM | data-model, FR-008, parity check | a check without a place was undefined; the studio parity check reads grants without a folder and would differ from the command line | fixed: no place = the rule before the change (FR-008, data model) |
| C1 | Coverage | MEDIUM | FR-009, contract | the error for an unreadable place had no code | fixed: `studio.consent.place` (exit 8) in the contract and T005 |
| I2 | Inconsistency | MEDIUM | tasks regex | named `cli.studio_parity.*`, which does not exist | fixed: `governance.r6_cli_parity`, `cli.r6_parity_execute`, `backlog.r8_170.ac01` |
| C2 | Coverage | LOW | SC-003 autosave | autosave is the window's timer over the same save path; covered by the save case | kept |
| A1 | Ambiguity | LOW | C3 window restore | covered through the shared restore function, not the window itself | kept (Assumptions) |

Coverage: FR-001 T002/T003/T009; FR-002 T004/T007; FR-003 T004/T007; FR-004 T005/T007; FR-005 T003/T007; FR-006 T004/T008;
FR-007 T008; FR-008 T004/T011; FR-009 T002/T005; FR-010 T010. SC-001 T007; SC-002 T007; SC-003 T008; SC-004 T008;
SC-005 T009. Constitution: no conflict. Critical 0; requirements 10; tasks 11; coverage 10/10.
