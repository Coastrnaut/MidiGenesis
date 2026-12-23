# Specification Analysis: MG-4142 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| F1 | Inconsistency | MEDIUM | tasks T009 | named a task of another id's tasks.md that does not exist yet | fixed: "the one build of the branch, once all five ids are implemented" |
| F2 | Inconsistency | LOW | spec Edge Cases vs research R4 | order of checks left out the non-string lane step | fixed: order now matches R4 |
| U1 | Underspecification | LOW | tasks T004 | a fixed line number tied the test to one file layout | fixed: N is the line where the entry starts |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001, FR-002, FR-003 | T004-T006 |
| FR-004 | T006, T007 |
| FR-005 | T008 |
| FR-006 | T001-T003, T009 |
| SC-001 | T004 | SC-002 | T007 | SC-003 | T008 | SC-004 | T001-T003, T009 |

Unmapped tasks: none (T010 is the converge record).

## Constitution

No conflict: the change stays in the Qt-free core, tests are planted and offline, no frozen hash or holdout touched.

## Metrics

Requirements 6 FR + 4 SC; tasks 10; coverage 100%; ambiguities 1 (fixed); duplications 0; critical 0; high 0.

## Next action

Implement T001-T008 (code and tests, no build) while the gate runs; T003 and T009 after the gate.

## Converge (speckit-converge, 2026-12-22, on 4d3594c78a)

Code read: src/mgl/chart_writer.cpp `replaceChart`; tests read: tests/cli/replace_errors.cmake, tests/cli/cli_faults_bytes.cmake.

| Item | Code line | Assertion read |
|------|-----------|----------------|
| FR-001 lanes shape | chart_writer.cpp:1460-1482 (`entryShape`, lanes allows lane, notes, generated) | replace_errors.cmake:69 (f), :71 (g), :74 (h) |
| FR-001 scopes shape | chart_writer.cpp:1467, 1474-1478 (scopes also requires section) | replace_errors.cmake:67 (e), :78 (i3) |
| FR-002 code, position, exit 5 | chart_writer.cpp:1464, 1470, 1472, 1477, 1480 (`chart.replace.field`, message starts with `lanes[I]`/`scopes[I]`); main.cpp:200-205 maps an unlisted code to 5; main.cpp:2494 adds the line | replace_errors.cmake:52-66 `field()`: `run(5 ...)` and `NAME.json line [0-9]+: [chart.replace.field]`; lines asserted for (e) 6, (g) 8, (i) 6 |
| FR-003 order | chart_writer.cpp:1463 object, 1466-1473 stray, 1474-1479 missing (lane, section, notes), 1480 lane string, then 1490/1534 lane code | (i) non-object, (g) stray, (h)/(e)/(i3) missing, (i2) non-string lane |
| FR-004 unknown lane 2 | chart_writer.cpp:1490 and 1534 `chart.replace.lane` unchanged; main.cpp:203 lists it as a bad argument | replace_errors.cmake:82-86 (j) lanes and scopes, `run(2 ...)` |
| FR-005 other refusals unchanged | chart_writer.cpp:1424 note shape, 1428 range, 1491 lane twice, 1535 both lists, 1537 section range, 1539 section twice (no edit) | replace_errors.cmake:96 (k1), 98 (k2), 100 (l1), 102 (m1), 103 (m2), 107 (m3), 109 (m4) |
| FR-006 bytes | diff of this id changes only refusal statements (1460-1490, 1531-1534) | cli_faults_bytes.cmake compares the corpus with the base recording (open: T003) |
| SC-001 planted | old code returns exit 2 "Unknown lane" for these entries | `field()`: `run(5 ...)` fails on 2, and `err MATCHES "Unknown lane"` is fatal (replace_errors.cmake:59) |
| SC-002 | as FR-004 | (j) |
| SC-003 | as FR-005 | (k1)-(m4) |
| SC-004 | as FR-006 | cli.cli_faults_bytes (open: T003, T009) |
| AC-1 / AC-2 / AC-3 | as FR-001..003 / FR-004 / FR-005 | as above |

Edge cases: `generated` allowed in both kinds (1468); `--out` never written on a refusal (asserted in `field()`, :62-64).

Outcome: converged for code and tests; no task appended. Still open by instruction (no builds or test runs now): T003
(record tests/cli/expected/cli_faults_bytes.tsv with the base binary) and T009 (run the targeted regex). Runtime risk to
watch in T009: (l1) assumes funk-002 section 1 ends at tick 7680, and (m3)/(m4) assume KICK has no crossing notes.
