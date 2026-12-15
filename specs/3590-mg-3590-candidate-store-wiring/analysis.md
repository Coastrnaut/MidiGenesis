# Specification Analysis Report: MG-3590

Read-only pass over spec.md, plan.md, tasks.md and the constitution (2026-12-14). Fixes applied after the pass are noted.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| C1 | Coverage | MEDIUM | spec Edge Cases (two windows) | No task tested concurrent windows | T004 covers it |
| I1 | Consistency | LOW | FR-004 vs MG-3588 FR-016 | Archive includes candidate records while raw replies are excluded | No conflict: records hold no transcripts or prompts (MG-3578 parameter filter); noted |
| A1 | Ambiguity | LOW | plan Performance Goals | 500-candidate listing and 1 s apply have no task | Accepted; measured by hand in quickstart, not a gate criterion |
| U1 | Underspecification | LOW | T005 | "other generate-class tool files" is a list read from write_class.cpp at implement time | Accepted; T007's registry check fails if one is missed |

**Coverage**: FR-001 T005, T007, T008, T012; FR-002 T003; FR-003 T003, T004; FR-004 T003, T016; FR-005 T006; FR-006 T008;
FR-007 T010; FR-008 T011; FR-009 T014; FR-010 T012, T013; FR-011 T002, T016; FR-012 T002; FR-013 T014; FR-014 T003, T004;
SC-001 T007; SC-002 T004; SC-003 T004; SC-004 T015; SC-005 T016.

**Constitution alignment**: none (one durable store; atomic commit with base token; Qt-free flow; historical fixtures kept).

**Metrics**: 14 FR, 5 SC, 17 tasks, coverage 100%, critical 0, high 0, medium 1 (fixed), low 3.

**Next action**: ready for /speckit-implement after the pinned gate; MG-3589 consumes CandidateFlow.
