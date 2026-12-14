# Specification Analysis Report: MG-3592

Read-only pass over spec.md, plan.md, tasks.md and the constitution (2026-12-14). Fixes applied after the pass are noted.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| I1 | Inconsistency | HIGH | plan Testing, T009 | The Qt-free core half was said to run "with the fake", but starting a program needs the Qt CLI provider, which mg_core cannot link | Fixed: the core half compares request bytes and feeds reply.txt directly; the zero-call proof and transport run in the GUI half (T010); plan updated |
| C1 | Coverage | MEDIUM | SC-003, SC-004 | No task checked preview-versus-sent hash or out-of-scope deltas in the live record | Fixed: T011 marks both |
| A1 | Ambiguity | LOW | data-model `kind: other` | The sixth case per verb is "other"; the contract names each one | Accepted; contract is the reference |
| D1 | Dependency | LOW | tasks Dependencies | Needs MG-3588..3591 implemented first | Stated; MG-3592 is scheduled last |

**Coverage**: FR-001 T003, T005..T008; FR-002 T005..T008; FR-003 T004, T010; FR-004 T009, T010; FR-005 T011, T013;
FR-006 T013; FR-007 T011; FR-008 T011, T013; FR-009 T014; FR-010 T002, T003; FR-011 T005..T008; FR-012 T011, T013;
SC-001 T009, T010; SC-002 T011, T013; SC-003 T011; SC-004 T007, T008, T011; SC-005 T014.

**Constitution alignment**: none after I1 (Qt-free core kept; mocks never counted as real; offline default).

**Metrics**: 12 FR, 5 SC, 15 tasks, coverage 100%, critical 0, high 1 (fixed), medium 1 (fixed), low 2.

**Next action**: ready for /speckit-implement once MG-3588..3591 are implemented and the pinned gate is green; the live
part waits for the PM GO.
