old: tests/r6/pipeline/bundle/test_bundle_canonical.py assertions: 9 new: tests/r6/pipeline/bundle/bundle_canonical.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py)

Counting rule (MG-970 research R6): one site per `f.append` (or failing `PP.report`) call in the old file, a loop body counted once. Subject: `mg_evidence bundle write` (and `run-all` for the two planted runs) run as a subprocess; the zip entries
are read with the test-only tests/r6/hb/hb_zip reader (the old side used Python's zipfile). Not converted: the
`--write-golden` option (it re-recorded the pinned golden file; a converted test never writes a pinned fixture).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 39 | three bundle runs (two --out, one default) exit 0 | bundle | BCN-001 | exact |
| 43 | the three zips are byte-identical | bundle | BCN-002 | exact |
| 48 | content part (run_id, content_root, content rows) equals golden-manifest.json | bundle | BCN-003 | exact |
| 53 | entry names sorted by UTF-8 bytes | zipform | BCN-004 | equivalent |
| 57 | every entry dated 1980-01-01 00:00:00, stored, mode 0100644 | zipform | BCN-005 | equivalent |
| 63 | every content/*.json is sorted-key indent-2 LF JSON (ensure_ascii=False) with no CR | zipform | BCN-006 | equivalent |
| 65 | content/E-81/song.mid bytes equal the fixture MIDI | zipform | BCN-007 | exact |
| 72 | each planted run-all (parents first, second) exits 0 with outcome complete | roots | BCN-008 | exact |
| 75 | the two content roots are equal and present | roots | BCN-009 | exact |

Equivalent rows: BCN-004..006 read the zip with hb_zip instead of zipfile (same fields: name bytes, DOS date and time,
method, external attributes, stored bytes); BCN-006 re-dumps with hb::pyDumps(ensure_ascii=False) instead of json.dumps.
