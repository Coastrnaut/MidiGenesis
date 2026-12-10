# Analyze report: MG-1048 (speckit-analyze Skill, 2026-12-09)

Artifacts: spec.md, plan.md (+ research, data model, contract additions, quickstart), tasks.md (T001-T017), constitution.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | tasks Implementation strategy vs implement gate | MVP text said US1 needs nothing beyond the gate while the gate requires the MG-1042 merge first | Fixed: MVP starts after T001 like everything else |
| C1 | Coverage | MEDIUM | T002, guard rule (b) | The 19-digit PCG32 multiplier and the 8-digit seed would be scanned by MG-1047's shared-constant rule without a citation | Fixed: both cited in `constants.txt` (T002) |
| O1 | Ordering | MEDIUM | S18 chain MG-1047 -> MG-1048 -> MG-1049 | MG-1048 waits on MG-1042, so MG-1049's guard tasks may wait too | Accepted: recorded in MG-1049 T019 (park guard tasks only, ask the lead about reordering) |
| U1 | Underspecification | LOW | T001 index format | The format is unknown until MG-1042 merges | Accepted: no provisional format (Clarifications); T001 records it before goldens |
| U2 | Underspecification | LOW | research R3 SE estimate | The density estimate for the quantile SE is a stated approximation | Accepted: the 0.02 x width floor dominates on the small exact cases; formula fixed before any run |
| D1 | Constitution | LOW | principle V Debug build | Agents build Release only | Accepted: owner speed rule; gate and CI build Debug |

No CRITICAL or HIGH findings.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 Holm/BH | T003, T009 |
| FR-002 bootstrap modes | T004, T011 |
| FR-003 PCG32 | T010 |
| FR-004 tolerances | T007, T008 |
| FR-005 goldens/planted | T003-T006 |
| FR-006 mutations | T006, T009, T011 |
| FR-007 three-way parity | T008, T013 |
| FR-008 native mode | T014 |
| FR-009 not-in-oracle list | T008 |
| FR-010 guard | T002, T015 |
| FR-011 no product/stats.py change | T017 |
| FR-012 author read rule | tasks header, T008 |
| FR-013 product surfaces, planted values | T008 |
| FR-014 quantile rule | T002, T004 |
| SC-001..SC-005 | T009, T011-T013, T016, T017 |

Metrics: 14 FR, 5 SC, 17 tasks; coverage 100%; ambiguities 0 open; duplications 0; critical 0.

## Next actions

Implement after MG-1047 is done and the lead names the MG-1042 commit.

## Re-analysis after the research objection, interim ruling and protocol review (2026-12-09 via PM)

Run through the speckit-analyze Skill after clarify, plan, checklist (29/29) and tasks were updated.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I2 | Inconsistency | MEDIUM | spec US3 #1 vs FR-015 | parity tolerance said "exact on fixed indices" for all bootstrap, BCa declares rel 1e-12 | fixed: US3 #1 names rel 1e-12 for `bca_ci` |
| U3 | Underspecification | LOW | FR-009 census | the header-declaration regex may miss overloads or inline helpers | accepted: T008 lists every declared name; research reviews the coverage report |
| D2 | Dependency | MEDIUM | T001 | MG-1042 still not merged; BCa and bootstrap exact goldens wait for its index format | accepted: implement stays parked on the lead's word; ICC and adjustments could proceed earlier but stay in order with S18 guard edits |
| C2 | Coverage | LOW | product finding (BCa fallback below 2 units) | evidence for it comes from research, not from reading product code | accepted: recorded as research's finding; the parity run on 2..19 non-zero captures, if any exist, shows it |

Coverage: FR-015 -> T004a, T011a, T008; FR-016 -> T004b, T005, T011a; FR-017 -> T016a; FR-018 -> T002, T013;
FR-009 -> T008. Metrics: 18 FR, 5 SC, 21 tasks; coverage 100%; critical 0; high 0.
