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
