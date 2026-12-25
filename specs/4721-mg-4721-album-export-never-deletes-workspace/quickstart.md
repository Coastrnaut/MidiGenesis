# Quickstart: validate MG-4721

Build (slot rules): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target midigenesis_ws midigenesis_studio_core mg_core_tests`

Run: `ctest --preset agent-ninja-release -R "^(workspace\.album_cli|listen\.cli_packet|workspace\.ws_cli_process)$" -j 8`

Expected planted checks in `workspace.album_cli` (each records every file and SHA-256 under the workspace before and after
and requires them equal):

| Id | Case | Expected |
|----|------|----------|
| ALB-047 | `--out` = parent of DIR, `--overwrite` | `ws.cli.inside_workspace`, parent and DIR unchanged |
| ALB-048 | `--out` = link/junction to the parent of DIR (skipped with a printed reason where links cannot be made) | refused, unchanged |
| ALB-049 | `--out` = DIR with other letter case | refused on a case-ignoring drive; printed rule otherwise |
| ALB-050 | `--out` = parent of DIR with other letter case | as ALB-049 |
| ALB-051 | pre-existing `<out>.mgold/marker.txt` and `<out>.mgtmp0/marker.txt`, overwrite export | ok, markers unchanged, target = album files only |
| ALB-052 | after ALB-051, no `<out>.mgtmp-*` or `<out>.mgold-*` left | none left |
| ALB-053 | `export --out <parent of DIR>/x.mid` is still allowed (a file beside DIR is not "holding" it) | ok |
| ALB-054 | `export --out <parent of DIR>` (a folder holding DIR) with `--overwrite` | refused `ws.cli.inside_workspace`, unchanged |

`listen.cli_packet`: `<K>/staging/marker.txt` planted before the first successful build keeps its SHA-256; the packet's
manifest equals the run without the marker.
