# Specification Analysis Report: MG-1372

Run of `/speckit-analyze` on spec.md, plan.md and tasks.md (with research.md, data-model.md and
contracts/usage-measure.md), 2026-12-22. The findings were fixed in the same commit as this report (column "Fix").

| ID | Category | Severity | Location(s) | Summary | Fix |
|----|----------|----------|-------------|---------|-----|
| T1 | Terminology | MEDIUM | spec.md User Story 1, FR-002, Key Entities; FR-006 code `bound_below_observed` | "observed" means two things: the reported sum (FR-002) and the total that is unknown when a call is unreported (FR-003, `output_tokens_observed`). The problem code compares the bound with the reported figure, yet says "observed". | Reported sum renamed "reported output tokens" in User Story 1, FR-002, Key Entities; "observed total" kept only for the total that may be unknown; code renamed `bound_below_reported` in spec, data-model, contract, research, tasks and the checklist note |
| I1 | Inconsistency | MEDIUM | research.md R4 vs plan.md Summary and R7 | R4 says "fully reported sessions keep byte-identical records and no golden changes" while the plan says mock sessions gain the keys | R4 rewritten to match the plan: offline and fully reported sessions unchanged, mock sessions with unreported calls gain the keys (R7) |
| C1 | Coverage | MEDIUM | spec.md SC-004; tasks.md T018 | SC-004 (existing fields identical) was checked only by "no failing golden" | T010 now asserts the all-reported session's `usage` object dump equals a literal pre-feature dump (byte check), and T018 keeps the regression run |
| C2 | Coverage | LOW | spec.md FR-009; tasks.md T010 | No task states that the scripted provider is in-process and makes no connection | T010 states the provider is an in-process `ai::ModelProvider` with no socket, client or credential |
| C3 | Coverage | LOW | spec.md SC-002 and User Story 2 scenario 3 | `below_reported` case is in SC-002 but the bad-label cases of FR-011 were not in SC-002 | Kept in T013 (65-byte and `/` labels); SC-002 is about the six figures, FR-011 is covered by T013 directly; no spec change |

**Coverage Summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 | yes | T003, T005, T006, T007 | per role and per loop turn |
| FR-002 | yes | T004, T008 | |
| FR-003 | yes | T009, T010 | null observed total |
| FR-004 | yes | T005, T006, T010 (P5) | |
| FR-005 | yes | T011, T012, T013 | |
| FR-006 | yes | T014, T015 | |
| FR-007 | yes | T007, T009, T010 (C1) | |
| FR-008 | yes | T008 | no change to the stop |
| FR-009 | yes | T010 (C2) | |
| FR-010 | yes | T005-T009 | output only |
| FR-011 | yes | T012, T013 | |
| SC-001 | yes | T010 | |
| SC-002 | yes | T013 | |
| SC-003 | yes | T015 | |
| SC-004 | yes | T010, T018 | |

**Constitution alignment**: no conflict (Qt-free core, offline, honest labels, privacy: integers only).

**Unmapped tasks**: none (T001, T002, T016-T018 are setup, guard and polish).

**Metrics**: 11 FR, 4 SC, 18 tasks, coverage 100%, ambiguities 1 (T1, fixed), duplications 0, critical 0.

**Next actions**: none blocking; the build agent may implement. Splits stay proposed (plan "Splits").
