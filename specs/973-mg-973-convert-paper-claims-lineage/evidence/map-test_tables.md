old: tests/r6/paper/tables/test_tables.py assertions: 37 new: tests/r6/paper/tables/tables.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py tables)

Counting rule (MG-970 research R6): one site per `ck.expect` call, a loop body counted once, plus the `expect` helper (collector row, also usage and scratch-folder errors) and the crash catch of main; 37 sites as in the spec inventory, one program with three modes. Subject: `mg_evidence claims holm` and `tables render` run as subprocesses on planted roots from tests/r6/hb/hb_claims_root.h plus the scenario's result fields, table specs and manuscript (the old side ran `evidence.py claims holm|tables`). Cells are re-rendered independently: half-even rounding on the decimal spelling (tests/r6/hb/decimal_text.h; the old side used Decimal(str(v))), the `< 0.001` rule, whitespace collapsing and pipe escaping copied verbatim. T3 for every row except TBL-013.
Equivalent row: TBL-013 scans the migrated C++ sources of the evidence tool for network APIs (winsock, sys/socket.h, curl/, qnetwork, ...) where the old file walked evidence.py's imports (socket, ssl, urllib, http, requests, ftplib, smtplib, asyncio).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 166 | the expect helper: failures collected, OK printed only when none failed (also usage or scratch folder) | collector | TBL-000 | exact |
| 192 | tables: exit 0, stdout {numbers: len(expected numbers), outcome tables_written, tables 2} | render | TBL-001 | exact |
| 196 | family table: E01, E02 adjusted p equal ref_holm([0.004, 0.4]) within 1e-12 | render | TBL-002 | exact |
| 198 | every check_fragments defect (fragment missing, marker id or lineage, row count, row cells, marker sha256) | render | TBL-003 | exact |
| 209 | the 14 literal cells of results-summary (Estimate, Interval, Holm p, p, n, Reason, Label, Outcome) | render | TBL-004 | exact |
| 211 | numbers.md lines equal expected_numbers | render | TBL-005 | exact |
| 212 | numbers.md line format | render | TBL-006 | exact |
| 213 | a number appears twice | render | TBL-007 | exact |
| 214 | outputs are numbers.md, results-summary.md, topic.md | render | TBL-008 | exact |
| 216 | docs/lab/paper/ changed | render | TBL-009 | exact |
| 217 | result files changed | render | TBL-010 | exact |
| 219 | out under docs/lab/paper: exit 2 and nothing written | refusals | TBL-011 | exact |
| 224 | refused(): no family table exit 3; unknown entry, unknown field, schema, no places, registry problem, stale family table exit 5; no spec folder exit 3; nothing written | refusals | TBL-012 | exact |
| 250 | no network module in the tables code | offline | TBL-013 | equivalent |
| 253 | the committed table specs on the repository: exit 0, tables 4 | repo | TBL-014 | exact |
| 264 | deterministic: exits 0 0 0 | determinism | TBL-015 | exact |
| 265 | stdout differs between renders | determinism | TBL-016 | exact |
| 266 | two renders differ | determinism | TBL-017 | exact |
| 269 | a render on another root differs (path leaked) | determinism | TBL-018 | exact |
| 272 | {name}: CR in output | determinism | TBL-019 | exact |
| 273 | {name}: path in output | determinism | TBL-020 | exact |
| 274 | {name}: timestamp in output | determinism | TBL-021 | exact |
| 276 | {name}: marker sha256 | determinism | TBL-022 | exact |
| 283 | all_outcomes: tables exit 0 | outcomes | TBL-023 | exact |
| 288 | one row per registered entry | outcomes | TBL-024 | exact |
| 289 | rows differ in column count | outcomes | TBL-025 | exact |
| 291 | outcomes are support, null, contrary, not_estimable, not_run | outcomes | TBL-026 | exact |
| 294 | reasons E05, E06, E08 | outcomes | TBL-027 | exact |
| 297 | labels: E07 the re-analysis label, others - | outcomes | TBL-028 | exact |
| 299 | intervals E04..E06 -, E07 [0.375, 0.625] | outcomes | TBL-029 | exact |
| 301 | clean render reported a defect | outcomes | TBL-030 | exact |
| 306 | a missing row was not detected | detector | TBL-031 | exact |
| 308 | planted number change did not apply | detector | TBL-032 | exact |
| 310 | a changed number was not detected | detector | TBL-033 | exact |
| 312 | results-summary differs from golden/results-summary.md (bytes, CRLF folded) | golden | TBL-034 | exact |
| 319 | a mock pipeline result became a row: exit 5, nothing written | outcomes | TBL-035 | exact |
| 334 | crash: any exception (and a failed claims holm) is a failure, never an OK | collector | TBL-036 | exact |
