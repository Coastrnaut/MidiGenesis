# Quickstart: validate MG-4721

Build (slot rules): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target midigenesis_ws midigenesis_studio_core mg_core_tests`

Run: `ctest --preset agent-ninja-release -R "^(workspace\.album_cli|listen\.cli_packet|workspace\.ws_cli_process)$" -j 8`

Expected planted checks in `workspace.album_cli` (each records every file and SHA-256 under the workspace before and after
and requires them equal):

| Id | Case | Expected |
|----|------|----------|
| ALB-047 | `--out` = parent of DIR, `--overwrite` | `ws.cli.inside_workspace`, parent and DIR unchanged |
| ALB-048 | `--out` = link/junction to the parent of DIR (skipped with a printed reason where links cannot be made) | refused, unchanged |
| ALB-049 | `--out` = DIR with other letter case | the drive decides (research R6): same folder -> refused `ws.cli.inside_workspace`; case-sensitive -> DIR unchanged, nothing written inside DIR, "case rule checked: sensitive" printed |
| ALB-050 | `--out` = parent of DIR with other letter case | as ALB-049 |
| ALB-051 | pre-existing `<out>.mgold/marker.txt` and `<out>.mgtmp0/marker.txt`, overwrite export | ok, markers unchanged, target = album files only |
| ALB-052 | after ALB-051, no `<out>.mgtmp-*` or `<out>.mgold-*` left | none left |
| ALB-053 | `export --out <parent of DIR>/x.mid` is still allowed (a file beside DIR is not "holding" it) | ok |
| ALB-054 | a copy of the workspace inside a folder named `holder.mid`; `export DIR --out <holder.mid> --overwrite` (the `.mid` name passes the format check at ws_cli.cpp:729-734, so the containment check is reached) | refused `ws.cli.inside_workspace`, unchanged |
| ALB-055 | Windows only (printed skip elsewhere): overwrite export while the test holds a file open inside the old target, so setting it aside fails | refused `ws.cli.io` "...nothing was changed"; old target files, `<out>.mgold/marker.txt` and the workspace unchanged; no `<out>.mgtmp-*` left |
| ALB-056 | a copy of the workspace inside a folder `holder`; `candidate export DIR --id any --out holder --overwrite` | refused `ws.cli.inside_workspace` before the store is opened; holder and the workspace unchanged |
| ALB-057 | Linux and macOS (printed skip on Windows and as root): overwrite export with a write-protected sub-folder inside the old target, so the final removal fails | exit 0; stderr notice and JSON `old_folder_kept` name `<out>.mgold-<16 hex>`; it holds the old files with the same bytes; target = album files only; workspace unchanged |
| ALB-058 | `--out` = a link (or junction) to a folder outside DIR, `--overwrite` (printed skip where links cannot be made) | refused `ws.cli.exists`; the link and the folder it points to unchanged; workspace unchanged |

`listen.cli_packet`: `<K>/staging/marker.txt` planted before the first successful build keeps its SHA-256; the packet's
manifest equals the run without the marker.
