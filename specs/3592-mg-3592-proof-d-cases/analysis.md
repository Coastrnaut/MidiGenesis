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

## Re-run 2026-12-14 after Codex ruling 9ede3ea1b (items 1, 2, 3, 5, 6)

Edits applied: readings with source and age, valid at most 10 minutes, invalid after any send, rechecked at launch,
missing readings block (US2-6, FR-006); D draws on its share of 4 in MG-3588's durable 24-send proof budget (D 4, B 6,
E 4, C 10; across projects and restarts; never reset; captured cases cost zero; started-then-cancelled sends count)
(US2-1, US2-5, FR-005, FR-007, edge case, research R3, data model, contract `proofd.no_budget`, T011, T013); 95% default
and "owner or explicitly named person sends" marked pending owner confirmation (US2, FR-006, FR-012, plan, T013); the
genre cause check is stated as outside D (clarification, edge case, T013). No D task covered it before, so none was
removed.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| P1 | Dependency | MEDIUM | FR-005, T011, T013 | D's budget accounting now depends on MG-3588 FR-018 (proof run D) | Fixed: the protocol sets the proof run to D; the record command reads the budget and refuses `proofd.no_budget` when it is missing |
| P2 | Pending decision | LOW | FR-006, FR-012 | Two owner confirmations pending (95% default; who sends) | Recorded; either answer changes only wording in the protocol and FR-012 |

Coverage unchanged (12 FR, 5 SC, 15 tasks, 100%); critical 0, high 0.

## Re-run 2026-12-14 after owner decision 91

Owner decision 91 (relayed by the PM: "yes approve all as recommended") confirms the 95% default (configurable or set
lower, with the 79% weekly stop) and that the owner makes the live sends in Studio, or a person the owner names later,
after the captured checks and with the same preview and consent, while the lead prepares and records. The "pending
owner confirmation" marks in the clarifications, US2, US2-4, FR-006, FR-012, the plan and protocol task T013 were
replaced with the decision. Finding P2 is closed. No new findings: critical 0, high 0; coverage unchanged (12 FR,
15 tasks, 100%).
