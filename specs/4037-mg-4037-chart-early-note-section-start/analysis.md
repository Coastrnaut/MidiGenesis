# Analysis: MG-4037 (speckit-analyze, 2026-12-22, before the build)

Read: spec.md, plan.md, tasks.md, data-model.md, contracts/early-note.md, constitution 3.1.0; code src/mgl/chart_expand.cpp.

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec FR-007, tasks T011 | TAKE: a chart-write of the early section writes a TAKE with kept edges (chart_expand.cpp:505-508 keeps notes that start before the section). Whether the early note then shows up both as a kept edge and in the TAKE is not shown by reading. | T011's round trip (same MIDI bytes, early note once in section 2) decides it; fix the code if it fails. |
| I1 | Inconsistency | LOW | spec SC-003 vs FR-004 | SC-003 says "lane, bar and pattern"; FR-004 and clarification 5 give the tick and the bar range 1..N. | Read SC-003's "bar" as the bar range, as clarification 5; no change. |
| I2 | Inconsistency | LOW | spec FR-005 | The refusal text changes for charts that are refused today with "outside its bars". FR-005 covers charts that build; no fixture is refused with that text (before table checked). | None. |
| C1 | Coverage | LOW | spec FR-007 (bends, locks) | Bends and locks are covered by reading only (bend code and the writer unchanged) plus the neighbours test's lane-event count; no fixture has a negative `late` or a TAKE, so the byte-identity run does not exercise them with an early note. | Record in converge. |

No constitution conflict: core stays Qt-free, deterministic (looseness is applied in note() after the bar check, chart_expand.cpp:177, so clarification 4 holds), synthetic charts only.

## FR/SC/AC table

| Item | Where it is met (code / test) | Task | Gap |
|------|-------------------------------|------|-----|
| FR-001 bar 1, table counts it | chart_expand.cpp:552-557 (bar = 0 for an early note before the section); test `later` (table rows equal twin, bar 1 used) | T005, T006 | none |
| FR-002 sounds at pushed time | Placed.at kept; test `later` (24-tick delta, one note in section 1) | T005, T006 | none |
| FR-003 first-section clamp + remark | note() clamp max(0,..); remark at chart_expand.cpp:555-556; chart_codes.cpp kExpand `chart.note.early_start`; test `first` | T007, T008 | none |
| FR-004 other outside notes refused with lane/pattern/section/tick/bars | chart_expand.cpp:558 StopIteration text; test `outside` (two cases) | T009, T010 | none |
| FR-005 byte identity | tests/cli/chart_early_note_bytes.cmake against tests/fixtures/chart/mg4037/before.tsv (240 rows) | T001, T012, T014 | run after build |
| FR-006 no overlap / zero length | SMF writer same-pitch trim (unchanged); test `later` soundingClean | T006 | none |
| FR-007 bends, TAKE, markers, locks, round trip | test `neighbours` (markers, lane events, mute, extract-write bytes) | T011 | U1 (TAKE edges), C1 |
| SC-001 two failure charts build | tests `later`, `first`; refusal by old binary recorded (T002) | T002, T006, T008 | none |
| SC-002 0 differences | chart.early_note_fixtures_identical | T014 | run after build |
| SC-003 outside refused | test `outside` | T010 | none |
| SC-004 planted fault fails tests | F1 in research.md | T015 | run after build |
| US1 AC1/AC2 | test `later` | T006 | none |
| US2 AC1 | test `first` | T008 | none |
| US3 AC1 | test `outside` | T010 | none |

Metrics: 7 FR + 4 SC + 4 AC; 15 tasks; coverage 100%; 0 critical, 0 high, 1 medium, 3 low.
