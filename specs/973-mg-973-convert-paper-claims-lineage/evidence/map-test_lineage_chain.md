old: tests/r6/paper/lineage/test_lineage_chain.py assertions: 21 new: tests/r6/paper/lineage/lineage_chain.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py lineage)

Counting rule (MG-970 research R6): one site per `f.append` call, a loop body counted once, plus the setup that raised in the old helper (make_run, row setup); the 18 sites of the spec inventory plus the 3 sites of lineage_common.validate_prov (the helper row of the inventory, mapped with this test). Subject: `mg_evidence lineage write|query` and `bundle write` run as subprocesses on the bundled fixture run (tests/r6/paper/lineage/lineage_common.h; the old side ran `evidence.py lineage|bundle`). T3: every row exact; conditions, expected hashes (sha256 of the fixture labels), seeds, command lines and exit codes copied verbatim. golden-lineage.json is compared through the HA canonical JSON comparison (spec clarification), the second write byte for byte as before.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 67 | make_run raised when the fixture copy or the bundle failed | setup | LCH-000 | exact |
| 28 | {name}: {n} table entities (exactly one r6:Table or r6:Number) | walk | LCH-001 | exact |
| 38 | {name}: render used {results} (the entries of WANT) | walk | LCH-002 | exact |
| 46 | {name}: {e} entry hash missing or wrong (h(Enn-entry)) | walk | LCH-003 | exact |
| 49 | {name}: {e} fixture hashes missing or wrong (h(fixture-manifest), h(fixture-set)) | walk | LCH-004 | exact |
| 51 | {name}: {e} seeds missing ([20261203, 20261204]) | walk | LCH-005 | exact |
| 55 | {name}: {e} executables (binary hash h(<exe>-bin), buildType Release, both programs) | walk | LCH-006 | exact |
| 58 | {name}: {e} command lines (the studio_core info --input song.json --clock line) | walk | LCH-007 | exact |
| 60 | {name}: {e} result has no sha256 | walk | LCH-008 | exact |
| 70 | write: exit 0, outcome written, records 3 | write | LCH-009 | exact |
| 73 | records are T1, T2, E-82__primary | write | LCH-010 | exact |
| 79 | a record holds an absolute path or a run timestamp | write | LCH-011 | exact |
| 84 | query T2: exit 0, chain starts table/T2, render/T2 and holds run/E-82 and entry/E82 | query | LCH-012 | exact |
| 86 | query of an unknown id is not exit 3 | query | LCH-013 | exact |
| 91 | a second write is not byte-identical | determinism | LCH-014 | exact |
| 96 | records differ from golden-lineage.json | golden | LCH-015 | exact |
| 110 | unknown result file, unknown number field, duplicate id: exit 5 and nothing written | refusals | LCH-016 | exact |
| 112 | write with a missing bundle is not exit 3 | refusals | LCH-017 | exact |
| 114 | write without --tables is not exit 2 | refusals | LCH-018 | exact |
| lineage_common.py 62, 65 | validate_prov: unknown section / section missing or empty | prov | LCH-019 | exact |
| lineage_common.py 69 | validate_prov: {id} has no prov:type | prov | LCH-020 | exact |
| lineage_common.py 76 | validate_prov: {rel} {rid}: {key} {ref} not defined | prov | LCH-021 | exact |
