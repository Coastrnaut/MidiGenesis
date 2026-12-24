# Outside converge: MG-3462

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome converged (0 gaps)

Entry points are the programs themselves: the Windows process receives its command line as UTF-8 because the
application manifest cmake/utf8_arguments.manifest (activeCodePage UTF-8) is linked into midigenesis
(src/CMakeLists.txt:132), midigenesis_mcp (src/CMakeLists.txt:183), midigenesis_visualhost
(src/visualhost/CMakeLists.txt:6) and mg_repo_check (tools/repo_check/CMakeLists.txt:33), each under `if(MSVC)`.
The old tools/repo_check/utf8_arguments.manifest is gone (moved). Gate test: cli.unicode_paths (tests/cli/CMakeLists.txt:626-639,
driver tests/cli/unicode_paths.cmake, judged by exit code; labels tier_gate; Passed in join-r1-product.log).

| Item | (a) caller from entry point (file:line) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | manifest in midigenesis / midigenesis_mcp / midigenesis_visualhost (lines above) | cli.unicode_paths steps 1-5 (unicode_paths.cmake generate :50-63, validate :64-68, midi-export :71-79, MCP --root :95-97, visualhost probe :100-110); tier_gate; Passed | n/a | no |
| FR-002 | same; paths built from the arguments (generate --out, midi-export --dir, --root, --projectm) | cli.unicode_paths (files exist in the planted folder, MCP prints the folder intact); tier_gate; Passed | n/a | no |
| FR-003 | tools/repo_check/CMakeLists.txt:33 (manifest from cmake/) | cli.unicode_paths step 6 (:113-125, check-package, manifest names the folder); tier_gate; Passed | n/a | no |
| FR-004 | same | cli.unicode_paths (ASCII twin compared: same bytes, same normalised validate output, same exit codes); tier_gate; Passed | n/a | no |
| FR-005 | midigenesis_ws gets no manifest (no target_sources for it; it reads the full command line itself) | n/a (unchanged program) | n/a | no |
| FR-006 | n/a (test) | cli.unicode_paths plants `Zażółć 日本語` under the build tree, removed at start; tier_gate; Passed | summary `cli.unicode_paths: OK (N checks)` | no |
| FR-007 | no core file changed (only CMake files and the test) | governance.qt_free_core (gate guard) | n/a | no |
| SC-001 | as FR-001/003 (6 runs) | cli.unicode_paths; tier_gate; Passed. Note: step 5 is skipped with a NOTE when no Qt (not the case in the gate build) | n/a | no |
| SC-002 | as FR-001 | cli.unicode_paths step 7 (:127-128, no "No mapping for the Unicode character"); tier_gate; Passed | the mapping text itself is checked absent | no |
| SC-003 | as FR-004 | cli.unicode_paths (byte-identical midi-export files and validate output); tier_gate; Passed | n/a | no |

Note (not a gap of this feature): mg_evidence also links the same manifest (tools/evidence/CMakeLists.txt:244-248),
added by later work that reuses it; FR-005 names only midigenesis_ws as unchanged.
