old: tests/r6/pipeline/cleanroom/test_cleanroom_compare.py assertions: 16 new: tests/r6/pipeline/cleanroom/cleanroom_compare.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py, and mg_evidence as a second tool when given)

Counting rule (MG-970 research R6): one site per `f.append` call in the old file, a loop body counted once (recount 16:
the spec's 11 predates the four chore C43 sites and the MG-953 cross-tool site). Subject: `mg_evidence cleanroom` (and
`bundle write` for the pairs) run as a subprocess. The old side ran every case once with evidence.py and once with
mg_evidence (MG-953); the converted test runs the migrated tool only. Not converted: `--write-golden` (a converted test
never writes a pinned fixture).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 41 | C43: record {preset windows-msvc, named_as windows-msvc-release} resolves to (windows-msvc, windows-msvc-release) | presets | CRC-001 | equivalent |
| 44 | C43: no build preset named windows-msvc with a configure preset (the old lookup finds nothing) | presets | CRC-002 | exact |
| 46 | C43: a record holding the build preset windows-msvc-release resolves to the same pair | presets | CRC-003 | equivalent |
| 48 | C43: an unknown preset does not resolve | presets | CRC-004 | equivalent |
| 63 | each pair: compare exits 0 with a JSON document | pairs | CRC-005 | exact |
| 68 | each pair: outcome identical | pairs | CRC-006 | exact |
| 70 | each pair: reference and candidate content roots equal | pairs | CRC-007 | exact |
| 72 | each pair: mode compare, schema midigenesis.r6.cleanroom_report.v1 | pairs | CRC-008 | exact |
| 76 | each pair: cleanroom-report.json equals stdout | report | CRC-009 | exact |
| 79 | each pair: cleanroom-report.md holds **identical** | report | CRC-010 | exact |
| 81 | each pair: no absolute temporary path in the report | report | CRC-011 | exact |
| 84 | binary_hash pair: raw/E-81/manifest.json names exactly the binary_sha256_informational field | envdiff | CRC-012 | exact |
| 86 | identical pair: no environment differences | envdiff | CRC-013 | exact |
| 89 | timestamps pair: raw/run.log [bytes], raw/E-81/manifest.json [started_utc] | envdiff | CRC-014 | exact |
| 94 | the three summaries equal compare-golden.json | envdiff | CRC-015 | exact |
| 111 | report files byte-identical between the two tools | report | CRC-016 | equivalent |

Equivalent rows: CRC-001, 003, 004 apply the C43 resolution rule, hand-written in the new source, to the committed
CMakePresets.json (the old side called evidence.py's cleanroom_presets in process; a converted test never calls the
subject's internals; the rule is the one both tools implement). CRC-016: with one tool left, the report files of the
identical pair must be byte-identical between two compare runs (the old site compared evidence.py's and mg_evidence's
files).
