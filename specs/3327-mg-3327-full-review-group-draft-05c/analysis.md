# Analysis: MG-3327 (2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | tasks header | The touched-area regex named a guessed test (`backlog.mg2605.`) | It now names backlog.r8_332.ac01_validation_and_compiler_codes_separate (fallback_stage_check, tests/core/CMakeLists.txt:108) |
| C1 | Coverage | MEDIUM | spec US1 scenario 3 against tasks | "an unreadable file" had no case | T008 adds a truncated .mid that must be `unavailable` with its code |
| C2 | Coverage | LOW | spec SC-001 | SC-001 asks for one fixture set holding every case, but the cases were separate | T005 adds `sc001_mixed` |
| U2 | Underspecification | LOW | tasks T003 | The LCM of 32 resolutions could overflow before the 2^40 check | It is now computed step by step, stopping at the cap |
| A1 | Ambiguity | LOW | spec FR-003 | Notes have no channel of their own | T003 takes the track's channel (score.h:56) |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T007, T008 |
| FR-002 | T004, T005, T006 |
| FR-003 | T003, T004, T005 (`resolution`, metadata) |
| FR-004 | T007, T008 `ac04_fallback` |
| FR-005 | T004, T005 `ac02_*`, T007, T008 |
| FR-006 | T005 `repeat`, T008 (no new file) |
| SC-001 | T005 `sc001_mixed` |
| SC-002 | T005 `ac01_equal_scores`, T006 `ac02_silent` |
| SC-003 | T005 `repeat`, T008 |

All four source asks have named cases: CX007-0098 (ac01), CX007-0144 (ac02), CX015-0123 (ac03) and CX016-0012 (ac04).

## Constitution and result

- No conflict: Qt-free orchestration module, offline, no writes, no stored project changed, no metric or registry row.
- 0 critical, 0 high, 2 medium and 3 low. All five are fixed.
