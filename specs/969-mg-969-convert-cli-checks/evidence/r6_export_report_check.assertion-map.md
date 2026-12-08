old: tests/scripts/r6_export_report_check.py assertions: 16 new: tests/scripts/r6_export_report_check.cpp
guard: old=if(Python3_EXECUTABLE) new=none (tests/cli/CMakeLists.txt; pass pattern `r6_export_report_check: OK items=[0-9]+` kept)

Counting rule (research R6): one site per `check(` call (12: lines 56, 77, 86, 90, 92, 95, 96, 100, 102, 105, 106,
112; loop sites count once), plus the four raising reads of the old check: the report files (lines 73/75), the report
`json.loads` (78), the golden `json.load` (84) and the manifest `json.load` / `manifest["files"]` (89/90). Subject: the
real `midigenesis export` (a process only) on the planted fixture against the sha256-pinned golden report
tests/fixtures/r6_export/planted.export_report.json (fixture-pins.txt); hashes with the test-only sha256.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 56 | "export %s exit %d: %s" (both exports; `if FAILS: return 1` after them) | export | EXR-001 | exact |
| 73 | `open(.../export_report.json)` of both bundles (lines 73 and 75; raised when missing) | read | EXR-002 | equivalent |
| 77 | "repeat export gives a byte-identical report" | repeat | EXR-003 | exact |
| 78 | `json.loads(raw1)` (raised on non-JSON) | read | EXR-004 | equivalent |
| 84 | `json.load(golden)` (raised when unreadable) | read | EXR-005 | equivalent |
| 86 | "golden: " + each difference ("missing item <key>", "extra item <key>", "item order differs", "field %s differs: %r != %r") | golden | EXR-006 | exact |
| 89 | `json.load(manifest.json)` (raised when unreadable) | read | EXR-007 | equivalent |
| 90 | "manifest lists the report sha256" | manifest | EXR-008 | exact |
| 92 | "structure check ran on the bundle score with no issues" | structure | EXR-009 | exact |
| 95 | "planted kind %s listed" (tempo_change, key_change, chord_duration, duplicate_pitch, same_pitch_overlap) | structure | EXR-010 | exact |
| 96 | "total equals items and counts" | structure | EXR-011 | exact |
| 100 | "one export_report line" | lines | EXR-012 | exact |
| 102 | "export_report line: <line>" (ends with `export_report.json items=<total>`) | lines | EXR-013 | exact |
| 105 | "export_drop lines %r == %r" (sorted `<kind>=<count>`) | lines | EXR-014 | exact |
| 106 | "existing midi_rewritten lines kept" | lines | EXR-015 | exact |
| 112 | "self-check: removing golden item %d (%s) is detected" (in-memory removal, every golden item) | golden | EXR-016 | exact |

Equivalent rows: EXR-002/004/005/007 replace an uncaught exception of the old check (traceback, exit 1, no OK line)
by one FAIL line and exit 1 at the same step. Item keys keep the old `json.dumps(item, sort_keys=True)` spelling
(", " and ": " separators, non-ASCII escaped); numbers keep their source spelling (the old check re-printed parsed
numbers; the items hold integers and null only, so the keys are byte-equal). `field %s differs: %r != %r` prints the
values as sorted-key JSON instead of Python reprs (diagnostic text only). The `--write-golden` developer mode is kept
(not run by CTest). The golden-item removal self-check works on this program's own reading of the golden file in
memory; no modified golden copy is committed.
