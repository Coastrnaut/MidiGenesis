# Analyze report: MG-1047 (speckit-analyze Skill, 2026-12-09)

Artifacts: spec.md, plan.md (+ research, data model, contracts, quickstart), tasks.md (T001-T026), constitution.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | data-model.md table vs spec FR-008 | Data model named null bounds only for Wilson and rule of three; FR-008 also covers Clopper-Pearson (null) and binomial/McNemar/Fisher empty inputs (p = 1) | Fixed: data model rows state the empty-input results |
| A1 | Ambiguity | MEDIUM | spec Edge Cases, T010 | "NaN input" is not expressible in JSON; unclear whether it is exit 3 (not JSON) or exit 5 | Fixed: a string "NaN" or a non-number in a numeric field, and 1e999, are exit 5 naming `diffs[i]`; non-JSON files exit 3 |
| C1 | Coverage / constraint | LOW | spec SC-006 vs machine-load rule | SC-006 asked for "under 60 s" but no timing may be measured during the run window, and the CTest timeout is 300 s | Fixed: SC-006 now "within its 300 s timeout, no timing measurement taken" |
| U1 | Underspecification | LOW | data-model `hodges_lehmann` | `walsh_count` result field appears only in the data model | Accepted: FR-003 delegates fields to the data model; field is an exact count golden |
| D1 | Constitution | LOW | plan Constitution Check, principle V (native Debug/Release) | Agents build Release only | Accepted: owner rule (CLAUDE.md speed rules, B6); the gate and CI build Debug |
| F1 | Format | LOW | tasks T009 | Two story labels [US2] [US3] on one task | Accepted: one planted folder serves both stories; no execution impact |

No CRITICAL or HIGH findings.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 separate program | T002, T013, T021 |
| FR-002 CLI, exit codes, MG-721 layout | T016 |
| FR-003 method ids | T003-T008, T015, T018 |
| FR-004 Wilcoxon enumeration | T003, T015 |
| FR-005 sign test | T004, T015 |
| FR-006 Hodges-Lehmann | T004, T015 |
| FR-007 proportion methods | T005-T008, T018 |
| FR-008 refusals and empty inputs | T005-T008, T010, T016, T018 |
| FR-009 goldens + manifest | T003-T008, T012, T013 |
| FR-010 tolerances | T003-T008, T016 |
| FR-011 tie defect | T003, T013, T015 |
| FR-012 planted expectations | T009, T013 |
| FR-013 guard rules | T011, T020 |
| FR-014 planted guard cases, 6/6 | T011, T021, T022 |
| FR-015 no product change | T025 |
| FR-016 authorship / not read | T002, tasks header rule, T026 |
| SC-001..SC-006 | T022/T023, T013/T017/T019, T024, T025 |

Metrics: 16 FR, 6 SC, 26 tasks; coverage 100%; ambiguities 1 (fixed); duplications 0; critical 0.

## Next actions

Proceed to /speckit-implement once the lead reports MG-1026 done and names the commit (T001). Research's R7 review of
the spec and a sample of goldens is noted in T026 as pending.
