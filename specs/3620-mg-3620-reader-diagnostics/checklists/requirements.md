# MG-3620 requirements review

- [x] Each of the three workflows names an observable result (finding, standard error line, routing field).
- [x] Every diagnostic has a code, a severity, a fire case and a no-fire case (FR-1..FR-7, SC-1).
- [x] The machine-readable format for severity routing is stated exactly for JSON and text (FR-8).
- [x] The no-change guarantee for MIDI bytes, exit codes and acceptance is stated and checked by a golden (FR-9, SC-2).
- [x] Severities follow owner decision 126 item 8: only lines the reader already refuses are errors.
- [x] Out-of-scope items (judge.py delivery, CLEAR, funk portability note) are named (FR-10).
- [x] Step 2 names its version line (CHART 3), its rules strings and what stays byte-identical (FR-19, SC-4).
- [x] Each step-2 rule has a version-3 case and a version-1 twin (SC-5).
- [x] Private charts are only counted locally and never committed (SC-3).
