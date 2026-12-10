# Analyze report: MG-1049 (speckit-analyze Skill, 2026-12-09)

Artifacts: spec.md, plan.md (+ research, data model, contract, quickstart), tasks.md (T001-T025), constitution.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| A1 | Ambiguity | MEDIUM | spec FR-007, map, T005 | "PC or HC" left the golden set open; AC04 coverage could miss one class | Fixed: both PC and HC goldens required; cadence goldens 7, SC-001 24 |
| I1 | Inconsistency / ordering | MEDIUM | tasks T019-T022 vs S18 | S18 puts MG-1049's guard edit after MG-1048, whose implement waits on MG-1042; MG-1049 could stall | Fixed: T019 parks only the guard tasks, reports to the lead and asks about an S18 reorder (default wait) |
| U1 | Underspecification | LOW | US1 #4 metadata trap | Only the key evidence of tonal findings is asserted, not the full tonal finding list | Accepted: AC01 is about the key finder; tonal rules have their own goldens |
| C1 | Coverage | LOW | T023 `core.r6_theory_voice_checkers` | That test needs Python and is unchanged here | Accepted: run as a regression only; MG-1050 owns its oracle switch |
| D1 | Constitution | LOW | principle V Debug build | Agents build Release only | Accepted: owner speed rule; gate and CI build Debug |

No CRITICAL or HIGH findings.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 separate program | T009, T014, T021 |
| FR-002 command, output, exit codes | T011, T014, T007 rows |
| FR-003 rules v1/v2 | T012, T013, T015-T017 |
| FR-004 not-read list | tasks header rule, T001 |
| FR-005 tables, `as` retired | T001, T013, T007 row |
| FR-006 protocol file | T001, T025 |
| FR-007 goldens per area | T002-T005 |
| FR-008 comparison | T009, T014 (compare) |
| FR-009 mutation switches | T007, T014-T017 |
| FR-010 planted expectations | T006, T009 |
| FR-011 guard additions | T010, T019-T022 |
| FR-012 no product change | T024 |
| SC-001..SC-005 | T018, T023, T024, T009 |

Metrics: 12 FR, 5 SC, 25 tasks; coverage 100%; ambiguities 1 (fixed); duplications 0; critical 0.

## Next actions

Implement after MG-1047 is done in this branch; guard tasks after MG-1047 and MG-1048 (S18) or on the lead's reorder.

## Re-analysis after the research protocol review (2026-12-09 via PM)

Run through the speckit-analyze Skill after clarify, plan, checklist (30/30) and tasks were updated.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I2 | Inconsistency | MEDIUM | contracts/oracle-theory-cli.md | `as` refusal message not stated; old reason could survive | fixed: contract quotes research's reason |
| I3 | Inconsistency | LOW | plan.md structure | PROTOCOL.md comment lacked the R2 exception, not-in-oracle table and divergence | fixed |
| A2 | Ambiguity | LOW | FR-005 | "product shares the table at key_estimate.cpp:17-21" is research's location; FR-004 forbids reading that file | accepted: PROTOCOL.md cites it as research's report (r8-key-profile-sources.md), body not opened |
| D2 | Dependency | LOW | T025 | primary-table read and second PROTOCOL review are research's | accepted: open items in the hand-back |
| C2 | Coverage | LOW | T5 | chord labeller and key parameters not implemented | accepted by design (research ruling): listed with reasons in PROTOCOL.md |

Coverage: FR-005 -> T001, T013; FR-006 -> T001; FR-013 -> T001, T025; FR-014 -> T001, T024a. Metrics: 14 FR, 5 SC,
26 tasks; coverage 100%; critical 0; high 0.
