# Analysis: MG-3362 (2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | tasks T007 `ac01` against spec SC-001 | SC-001 asks for every shipped control to be responsive on the default design, but `ac01` used 4 seeds | `ac01` now uses the 5 x 8 x 3 design, with TIMEOUT 900 |
| U1 | Underspecification | MEDIUM | tasks header | The touched-area regex was a guess (`catalog`) | It now names the real catalog checks: core.r6_studio_catalog_schema and governance.r6_studio_catalog_docs (tests/cli/studio/catalog/catalog.cmake:12, 35) |
| A1 | Ambiguity | LOW | tasks T010 | "exit 0 or 5 with a verdict" allowed any exit | The exit is now tied to the verdict: 0 exactly when responsive |
| C1 | Coverage | LOW | tasks T008 `undefined_as_zero` | The planted compose failure relied on an unchecked refusal | It now cites `song.bad_tempo` (src/generators/song.cpp:799, 40..200) |

Checked and found to hold: requestFromPlan fills explicit sections (src/ai/ai.cpp:985), so applyWizardDials and the energy
control act on them.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T003 |
| FR-002 | T003, T004, T009 |
| FR-003 | T005, T008 |
| FR-004 | T009, T010 |
| FR-005 | T004 (report fields only) |
| FR-006 | T007 `repeat`, T010 |
| SC-001 | T007 `ac01`, `ac02` |
| SC-002 | T007 `shuffled`, T008 `inert`, `tempo_leak` |
| SC-003 | T007 `repeat`, T010 |

Both source asks have named cases: P-E-0158 (`ac01`, `inert`) and RR19-0025 (`ac02`, `inert`).

## Constitution and result

- No conflict: Qt-free core module, offline, no provider, no stored project read, and no registry row (decision 325).
- 0 critical, 0 high, 2 medium and 2 low. All four are fixed.
