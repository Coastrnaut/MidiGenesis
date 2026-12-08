old: tests/r6/paper/drift/test_drift.py assertions: 28 new: tests/r6/paper/drift/drift.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form imported evidence.py)

Counting rule (MG-970 research R6): one site per `ck.expect` call, a loop body counted once, plus the `expect` helper (collector row) and the crash catch of main (24), plus the raise sites of the old helpers counted by the spec inventory (28): the heading lookup, the fragment reading and the results-section lookup, now explicit checks (DRF-025..027). Subject: `mg_evidence tables drift` run as a subprocess for every manuscript (the old file called evidence.drift_check in-process; at most four subprocesses at once). The study's positions come from tests/r6/hb/pyrandom.h (CPython random.Random reimplemented test-only); its self-checks DRF-SC-1..5 (getrandbits, randrange, kill-point draws) and DRF-013 (random()) run first and stop the planted case on a mismatch, so the planted edits equal the old ones. The numeral-spot, column-cell, plant and benign routines are ported line by line; NUMERAL and CELL_NUM (look-behind patterns) are hand-written scanners. T3 for every row except those named below.
Equivalent rows: DRF-012 times the study with subprocess checks (old: in-process), same 60 s bound. DRF-015 compares the coverage ratio with round(marked / total, 4) computed through the 17-digit spelling and half-even decimal rounding (old: Python round). DRF-025..027 make the old helpers' raise sites explicit.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 41 | the expect helper: failures collected, OK printed only when none failed (also usage or scratch folder) | collector | DRF-000 | exact |
| 243 | clean: exit 0, outcome clean | clean | DRF-001 | exact |
| 246 | coverage ratio 1.0 and total > 0 | clean | DRF-002 | exact |
| 247 | regions {numbers 19, tables 2} | clean | DRF-003 | exact |
| 248 | warnings [] | clean | DRF-004 | exact |
| 252 | CRLF with trailing spaces: exit 0, clean | clean | DRF-005 | exact |
| 253 | the fixture manuscript changed | readonly | DRF-006 | exact |
| 254 | the real manuscript changed | readonly | DRF-007 | exact |
| 262 | every edit class: detected 40, misplaced 0 | study | DRF-008 | exact |
| 264 | every benign class: alarms 0 | study | DRF-009 | exact |
| 266 | the study is not deterministic | study | DRF-010 | exact |
| 267 | report differs from report-golden.json | study | DRF-011 | exact |
| 269 | study took under 60 s | study | DRF-012 | equivalent |
| 210 | random.Random draws (random()) equal CPython's (implicit in the old file) | study | DRF-013 | exact |
| 278 | unmarked items (line, manuscript) = (rs+3, 12), (rs+3, 40), (rs+3, -0.5) | unmarked | DRF-014 | exact |
| 281 | coverage total = marked + 3, ratio = round(marked / total, 4) < 1 | unmarked | DRF-015 | equivalent |
| 284 | numerals outside a results section and in comments are ignored | unmarked | DRF-016 | exact |
| 290 | real manuscript: exit 0, clean, coverage {0, 0, 0}, warning no r6 marker | real | DRF-017 | exact |
| 293 | the real manuscript changed | readonly | DRF-018 | exact |
| 299 | unclosed region at the opening line naming the table | refusals | DRF-019 | exact |
| 305 | unknown table id and unknown number id: exit 3 | refusals | DRF-020 | exact |
| 306 | missing manuscript: exit 3 | refusals | DRF-021 | exact |
| 307 | missing tables folder: exit 3 | refusals | DRF-022 | exact |
| 308 | bad arguments: exit 2 | refusals | DRF-023 | exact |
| 324 | crash: any exception is a failure, never an OK | collector | DRF-024 | exact |
| 60 | drift_fragments of fixtures/tables (2 fragments, 19 numbers) | fixture | DRF-025 | equivalent |
| 59 | real.index("## 5. Results") raised when the heading is missing | fixture | DRF-026 | equivalent |
| 82 | lines.index of the results-section markers raised when missing | fixture | DRF-027 | equivalent |
