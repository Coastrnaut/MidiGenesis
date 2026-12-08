old: tests/r6/pipeline/bundle/test_bundle_verify.py assertions: 10 new: tests/r6/pipeline/bundle/bundle_verify.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py)

Counting rule (MG-970 research R6): one site per `f.append` (or failing `PP.report`) call in the old file, a loop body counted once. Subject: `mg_evidence bundle verify|write` run as a subprocess (the old side ran `evidence.py verify|bundle`); the
planted zips are written with the test-only tests/r6/hb/hb_zip writer (the old side used Python's zipfile).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 48 | every verify call exits with its wanted code (untouched 0, cases 0, absent 3, text 3, no manifest 5) | verify | BVF-001 | exact |
| 52 | the untouched bundle verifies (outcome verified) | verify | BVF-002 | exact |
| 56 | a changed run-folder byte (plan.json E81 -> E82) changes the content root | verify | BVF-003 | exact |
| 71 | changed/removed/added entry and edited root: bundle_mismatch naming {path, reason} | verify | BVF-004 | equivalent |
| 78 | verify without a bundle exits 2 | usage | BVF-005 | exact |
| 83 | bundle of an empty folder and of a file path exits 3 | usage | BVF-006 | exact |
| 92 | bundle of the odd folder exits 0 | odd | BVF-007 | exact |
| 96 | the non-UTF-8 file is stored byte for byte | odd | BVF-008 | exact |
| 101 | the non-ASCII name carries the UTF-8 flag 0x800 | odd | BVF-010 | exact |
| 98 | unparsable JSON kept as canonical text (CRLF -> LF) | odd | BVF-009 | exact |

Equivalent row: BVF-004 plants the edited root by replacing the content_root value in the manifest text (the old side
re-dumped the parsed object with json.dumps; only the root value reaches the verdict) and writes the planted zips with
hb_zip; the added entry gets mode 0600 and the fixed 1980 date (zipfile used the current time; verify reports it as
unlisted either way).
