# Analysis: MG-3337 (2026-12-22)

## Findings

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | HIGH | plan Design 1, tasks T002/T005/T007 | scoreVoices was keyed by (track, start, pitch). The two notes of the AC-1 unison pair share that key, so they could not get different voices and AC-1 could not pass | The key now includes the length. The MIDI risk's length before the writer comes from ExportRisk.from (smf_located.h:46). Plan, tasks and data model updated |
| I1 | Inconsistency | MEDIUM | tasks T008 | Test registration named per-case tests without the repo's pattern (`mg_test_program(mg_core_tests ...)`, tests/core/CMakeLists.txt:564) | Pattern written into T008. The same fix was applied to MG-3335 T006 |
| I2 | Inconsistency | LOW | tasks header | The touched-area regex named a `test_musicxml` test that does not exist | Replaced with `core\.musicxml_` and `export\.musicxml_xsd` |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T004-T006 |
| FR-002 | T005 |
| FR-003 | T001, T006 |
| FR-004 | T004, T008 |
| FR-005 | T004 |
| FR-006 | T010 |
| FR-007 | T011 |
| SC-001 | T007, T008, T010 |
| SC-002 | T007, T008 |
| SC-003 | T010 |

## Constitution and result

- No constitution conflict. mg_core stays Qt-free and the command writes nothing.
- The GUI is split off as MG-3337b, in the studio window slot.
- 0 critical, 1 high, 1 medium and 1 low. All three are fixed.
