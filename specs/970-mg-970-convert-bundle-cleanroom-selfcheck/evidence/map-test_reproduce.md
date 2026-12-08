old: tests/r6/pipeline/reproduce/test_reproduce.py assertions: 30 new: tests/r6/pipeline/reproduce/reproduce.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py, and mg_evidence as a second tool when given)

Counting rule (MG-970 research R6): one site per `ck.expect` call in the old file, a loop body counted once. Subject:
`mg_evidence reproduce` (and the setup steps `run-all`, `claims holm|table`, `tables render`) run as a subprocess on a
planted root (tests/r6/hb). The old side ran each case once with evidence.py and once with mg_evidence (MG-954); the
converted test runs the migrated tool only. test_reproduce.py itself stays in the tree while tests/r6/r7/reproduce_check.py
and tests/r6/r7/release_check.py import it (MG-971 T024 note); it is no longer registered as a CTest.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 57 | committed root: the clean run-all exits 0, outcome complete | setup | RPR-001 | exact |
| 71 | committed root: claims holm, claims table and the tables render exit 0 | setup | RPR-002 | equivalent |
| 110 | rebuilds: exit 0, outcome reproduced | rebuilds | RPR-003 | exact |
| 112 | rebuilds: compared.entries 2 | rebuilds | RPR-004 | exact |
| 113 | rebuilds: compared.files 7 | rebuilds | RPR-005 | exact |
| 114 | rebuilds: build_check.ok true | rebuilds | RPR-006 | exact |
| 115 | rebuilds: classes.timing_keys holds wall_ms, timing_entries [E46] | rebuilds | RPR-007 | exact |
| 117 | rebuilds: not_committed [] | rebuilds | RPR-008 | exact |
| 118 | rebuilds: no committed file changed (sha256 of every file outside .git and out) | rebuilds | RPR-009 | exact |
| 120 | rebuilds: reproduce-report.json equals stdout | rebuilds | RPR-010 | exact |
| 122 | rebuilds: re-run statuses [ran, ran] | rebuilds | RPR-011 | exact |
| 127 | rebuilds: without a committed claim table, exit 0 and not_committed [claim-table.md] | rebuilds | RPR-012 | exact |
| 138 | planted difference: exit 5, outcome differs | difference | RPR-013 | exact |
| 139 | planted difference: first difference E-81/result.json primary.estimate committed 3.0 rebuilt 1.0 | difference | RPR-014 | equivalent |
| 147 | table edit: exit 5, first difference tables/results-summary.md at "line ..." | difference | RPR-015 | exact |
| 152 | removed E-82 results: exit 5, a difference under E-82/ | difference | RPR-016 | exact |
| 164 | timing: exit 0, outcome reproduced | timing | RPR-017 | exact |
| 167 | timing: started_utc listed with committed 2020-01-01T00:00:00Z and a rebuilt value | timing | RPR-018 | exact |
| 168 | timing: wall_ms listed | timing | RPR-019 | exact |
| 169 | timing: volatile_ignored >= 2 | timing | RPR-020 | exact |
| 173 | timing: a non-timing manifest change (exclusions) gives exit 5 at path exclusions | timing | RPR-021 | exact |
| 185 | wrong build: exit 5, outcome wrong_build | wrongbuild | RPR-022 | exact |
| 186 | wrong build: build_check.reason names source_commit | wrongbuild | RPR-023 | exact |
| 187 | wrong build: no entry ran (no repro/pipeline folder) | wrongbuild | RPR-024 | exact |
| 191 | no evidence-build record: exit 3 | wrongbuild | RPR-025 | exact |
| 195 | no --build-dir: exit 2 | wrongbuild | RPR-026 | exact |
| 197 | missing build folder: exit 3 | wrongbuild | RPR-027 | exact |
| 225 | a crash is a failure | main | RPR-028 | exact |
| 213 | the slot binaries are required | main | RPR-029 | exact |
| 219 | the planted root is never the repository checkout | main | RPR-030 | exact |

Equivalent rows: RPR-002 renders the tables with `mg_evidence tables render` (the old evidence.py pass ran `tables`);
RPR-014 compares the committed and rebuilt values numerically from their JSON spelling (the old side compared Python
floats), and the planted edit re-spells the estimate as a Python float repr.
