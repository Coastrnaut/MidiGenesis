# Converge: MG-4160 (speckit-converge, 2026-12-22, by reading at 337b148677)

Outcome: one task appended (T014, Phase 7). Checked 6 FR, 4 SC and the 4 acceptance criteria (AC-1..AC-4), the plan's
touch-points and constitution I-VII. Judged by reading the code and the tests; no script. Not yet built or run: the lead
moved the build to a77's integration tree (integ/w1-batch-q-try); the tests run from its q-try drop (T014).
T = tests/cli/mgl/mg4160_part_edits.cmake, M = tests/core_standalone/mg4160_mcp_rest_check.cpp.

| Item | Met by (code) | Assertion read | Gap |
|------|---------------|----------------|-----|
| FR-001 / AC-1 | src/mgl/fill.cpp:92-99 (keeps the fill engine's PARAMs plus density_mode/energy_entry, `paramsLeftOut`, restore op gets the part's own map); src/mgl/transaction.cpp:400, :422 (`TxOp::params`, include/midigenesis/mgl/transaction.h:61); src/cli/mgl_cli.cpp:1013-1017 (note line), :1040 (receipt) | T:43 note names `energy`, T:44 receipt field, T:45 `fromBar` 8, T:46 no `unknown_param`, T:48 the out plan keeps `ENGINE drums_rock` and `PARAM energy = 0.8` | not run (T014) |
| FR-002 | fill.cpp:97 (ops unchanged unless something is left out) | T:55 nothing named without PARAMs | none by reading; bytes against the old binary are not compared (the ops are the same objects) |
| FR-003 / AC-2 | transaction.cpp:184 (`R` stored as `r`); src/mcp/tools/melody_tools.cpp:452 | T:64-72 R and r patches give the same project and plan; T:75 plan text `MOTIF C4 R G4 E4`; M:51-59 same motif and notes for R and r; M:61 `x` still `mcp.melody.bad_pitch` | not run (T014) |
| FR-004 / AC-3 | mgl_cli.cpp:606-610 (`--seed-keys name|position`, usage error otherwise), :79 usage line, docs/mgl/README.md (same line) | T:107-108 `bogus` exits 2 naming the choices; T:109 no file written | not run (T014) |
| FR-005 / AC-3 | mgl_cli.cpp:643-654 (warning per renamed place, name absent from the base, before the file is written) | T:80 warning names BEATS and DRUMS, T:81 names `--seed-keys position`, T:84-86 exactly once, T:88 none without a rename, T:106 none in position mode | not run (T014) |
| FR-006 / AC-4 | default `cellSeedKeys` unchanged (Name) | T same mode: 24 main plans (T:116) give equal bytes with and without `--seed-keys name` (T:125) | not run (T014) |
| SC-001 | as FR-001, FR-002 | T:43-48, T:55 | not run |
| SC-002 | as FR-003 | T:71 | not run |
| SC-003 | as FR-005; position mode keeps notes | T:84-86, T:93 name mode differs (the plant is real), T:102 position mode equal after the same-length name swap | not run |
| SC-004 | as FR-006 | T:116, T:125 | not run |
| Constitution I (Qt-free core) | fill.cpp and transaction.cpp are mg_core; no Qt include | by reading | none |
| Constitution II (offline) | no provider, no network | by reading | none |

Planted faults (T012/T014): the PARAM filter in planFill, the R mapping in replaceMotif, the R accept in applyMotif,
the rename warning, the `--seed-keys` parse.
