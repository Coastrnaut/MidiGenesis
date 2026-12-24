# MG-1787 converge (2026-12-22, slot 5, reading only)

Read spec.md, plan.md, tasks.md, contracts/ws-export-refusal.md, src/cli_ws/ws_cli.cpp (formatExtensions table,
cmdExport :575-600, help :182) and tests/cli/ws_export_extension_guard.cmake (registered
backlog.cap_0300.ac01_refuse_export_format_not_matching_fi; passes when run directly after the 2026-12-22 --json fix).
Constitution: CLI change only (no mg_core change); offline; no MGL or workspace format change.

| Item | Met by | Result |
|---|---|---|
| FR-001 with --format, a target whose last extension is not the format's own is refused, exit 2, ws.cli.usage | ws_cli.cpp:592-600; test 15 pairs + `take` + `take.txt` = 17 refused | met |
| FR-002 refusal names the format and extensions and says nothing was written; archive keeps its own text | ws_cli.cpp:600 message; test regex on stderr and on the --json message; archive case keeps "must end with .mgarchive" | met |
| FR-003 refused export leaves the target absent or byte-identical | judge() before/after state per case; keep.mgproj with --overwrite unchanged | met |
| FR-004 check before any file system access | ws_cli.cpp:578-600: only argument and name checks precede it; exists/inside/folder checks come after | met |
| FR-005 matching pairs and no --format behave and write as before | write path unchanged; test accepted names write; guessed .mid equals --format mid bytes; guessed .txt still refused | met (same-build comparison; LOW: no old-binary byte comparison) |
| FR-006 planted `cli-ws-export-output` | test: the outcome of a skipped refuse step (exit 0 and bytes at a mismatched name) fails judge() | met |
| SC-001 17 refused, target absent or unchanged | test count check `_refused EQUAL 17` | met |
| SC-002 5 matching pairs write | take.mid, take.MIDI (.midi), take.mgproj, take.json, take.mgarchive, plus take.v2.mid | met |
| SC-003 planted fault fails the verdict | test planted case | met |
| SC-004 0 bytes change for matching pairs | as FR-005 | met (LOW as FR-005) |
| US1/AC1 mid -> take.mgproj refused, nothing written | 15-pair loop | met |
| US1/AC2 existing file with --overwrite unchanged | keep.mgproj case (format mid); spec names take.json, same rule | met |
| US1/AC3 letter case (take.MID) | take.MIDI accepted | met (case differs from the spec's example, LOW) |
| US1/AC4 no --format guesses as before | guess.mid / guess.txt | met |
| US1/AC5 --json envelope | j.mgproj: code ws.cli.usage, message checked | met |
| Edges: no extension, unknown extension, several dots, before disk checks, archive text | take, take.txt, take.v2.mid, FR-004 reading, archive case | met |
| Help and reference text | ws_cli.cpp:182; docs/cli/README.md:4094 | met |
| Honesty entry | tests/r6/end_user_paths/honesty-reasons.json ws-export-extension-guard-mg1787 | met |

Outcome: converged; two LOW notes. tasks.md unchanged.

## First look, group 2 (2026-12-23, code copy at d65a015936; speckit-converge through the Skill)

Outcome: converged by reading; tasks.md unchanged. The converge that counts runs after the final merge of main (brief 5b).
Path from the entry point: `midigenesis_ws export DIR --format F --out FILE` -> src/cli_ws/main.cpp:52 `wscli::run` ->
src/cli_ws/ws_cli.cpp:2733 `run` -> :2790 `cmdExport` -> :741-752 the refusal (before any disk access at :754).

| Item | Entry point, input | Visible result | Stored | Code | Registered test (labels from `ctest -N` after the build) |
|---|---|---|---|---|---|
| FR-001, SC-001, US1/AC1, edges | `midigenesis_ws export ws --format mid --out take.mgproj` (17 cases) | exit 2, `ws.cli.usage` | nothing written | ws_cli.cpp:741-752 | backlog.cap_0300.ac01_refuse_export_format_not_matching_fi (tests/cli/CMakeLists.txt:1376); also cli.group2_song_folder_e2e step 2 |
| FR-002, US1/AC5 | same, `--json` | message names the format, its extensions and "nothing was written"; archive keeps its text | nothing | ws_cli.cpp:747-750, :739 | same |
| FR-003, US1/AC2 | `--overwrite` on an existing file | exit 2 | target byte-identical | ws_cli.cpp:741 before :756 | same |
| FR-004 | any mismatch | exit 2 | no disk access | ws_cli.cpp:741 before :754 | same (by reading the order) |
| FR-005, SC-002, SC-004, US1/AC3-4 | matching names, no `--format` | exit 0 | the file, same bytes as before | ws_cli.cpp:730 guess unchanged | same (same-build comparison; LOW: no old-binary bytes) |
| FR-006, SC-003 | planted `cli-ws-export-output` in the test | verdict fails | - | tests/cli/ws_export_extension_guard.cmake | same |
| Help and page | `midigenesis_ws --help` | line 215 | - | ws_cli.cpp:215 | docs/cli/README.md:4832 |

Open: the test names and labels from `ctest -N` in the build of the final commit; the run log.
