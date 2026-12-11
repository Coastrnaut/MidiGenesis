# Analysis: MG-1102 (spec.md, plan.md, tasks.md), 2026-12-10

## Findings

| ID | Category | Severity | Location(s) | Summary | Disposition |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | HIGH | S-6 mutation log G10a, G10b; data-model Result | The planted values "flag: ppq_not_integral" (G10a) and "onset of p4 2881, rounded" (G10b) name no Result field: the result has flags but no flag count, and an invalid output has no tuples. | Fixed: Result gains `flag_count` (invalidating flags). G10a expects 0 with plant 1. G10b expects 1 with plant 0, because a rounding implementation raises no flag, which is the error S-6 models. data-model.md and T005 updated. |
| I2 | Inconsistency | HIGH | S-6 mutation log G14; data-model Result | The G14 planted value is a tuple, but the result has only counts. | Fixed: Result gains `O_list` (sorted output tuples in the lock set). G14 expects the three S-6 tuples; the plant replaces (64, 100, 200, 90) with (64, 100, 100, 90). |
| I3 | Underspecification | MEDIUM | S-6 mutation log G07, G08, G16, G11b, G22 | Planted values written as fractions ("8/9", "1/1", "1/2") or "P = 1" span two fields. | Fixed in T005: one field per plant. G07 P_den 9. G08 P_den 1. G16 P_num 1, against expected 4/8 (P_num 4). G11b P_num 8. G22 `P_defined` true. |
| I4 | Underspecification | MEDIUM | US4, T011 | The G21a and G21c planted key labels are compared by the driver against the theory oracle's label, not by `compare`. | Accepted. T011 handles the `key` field: the expected label must equal the theory oracle's label, and the planted label must not. |
| U1 | Underspecification | LOW | research R7, T010 | The `lifo` switch needs its own pairing in the lock oracle, because MG-1037's layer is not edited. | Accepted. It is a test-only path, documented in PROTOCOL; it never runs without `--plant lifo`. |
| C1 | Coverage | LOW | FR-015 | `tests/fixtures/pins-manifest.json` is edited by T012 but is not named in FR-015. | Accepted. FR-015 lists folders that must not change, and pins-manifest is not among them; T012 names the edit. |
| D1 | Duplication | LOW | spec Clarifications and FR-013 | The G21d status appears twice. | Accepted. They agree. |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T012 |
| FR-002 | T008 |
| FR-003 | T007, T009 |
| FR-004 | T007, T009 |
| FR-005 | T007 |
| FR-006 | T009 |
| FR-007 | T007 |
| FR-008 | T007 |
| FR-009 | T013 |
| FR-010 | T002-T006, T011 |
| FR-011 | T011 |
| FR-012 | T010 |
| FR-013 | T011 |
| FR-014 | T014 |
| FR-015 | T016 |
| FR-016 | T011, T016 |
| FR-017 | T009 |
| FR-018 | T009, T011 |
| SC-001..SC-005 | T011, T015, T016 |

## Metrics

- 18 functional requirements and 5 success criteria.
- 17 tasks.
- Coverage: 100%.
- 1 ambiguity, now fixed. 1 duplication, accepted. 0 critical.

## Constitution

No conflict: native C++/CMake, offline, deterministic, test-first, provenance.

## Re-analysis 2026-12-10 (research positions a6)

| ID | Severity | Finding | Disposition |
|----|----------|---------|-------------|
| F1 | MEDIUM | FR-015 forbids src/ and include/ edits, and this branch edits the product SMF reader and kit check | Fixed: the research-positions section assigns those edits to MG-1045 (T024-T025) |
| F2 | LOW | plan.md and research.md still describe the product leg as "not run until MG-1045" | Accepted: historical decision text; the product leg has run since T018 and FR-011 covers both states |
| C1 | LOW | Phase 9 T024, T026, T027 open | Done at implement |

Coverage: FR-013 -> T024, T027; FR-014 -> T025; SC-002 (30 planted) -> T024, T027; no constitution conflict; 0 critical.
