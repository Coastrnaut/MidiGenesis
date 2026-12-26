# Quickstart: validate MG-4721

Build (slot rules): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target midigenesis_ws midigenesis_studio_core mg_core_tests`

Run: `ctest --preset agent-ninja-release -R "^(workspace\.album_cli|listen\.cli_packet|workspace\.ws_cli_process)$" -j 8`

Expected planted checks in `workspace.album_cli` (each records every file and SHA-256 under the workspace before and after
and requires them equal):

| Id | Case | Expected |
|----|------|----------|
| ALB-047 | `--out` = parent of DIR, `--overwrite` | `ws.cli.inside_workspace`, parent and DIR unchanged |
| ALB-048 | `--out` = link/junction to the parent of DIR (skipped with a printed reason where links cannot be made) | refused `ws.cli.inside_workspace`, unchanged |
| ALB-049 | `--out` = DIR with other letter case | the drive decides (research R6): same folder -> refused `ws.cli.inside_workspace`; case-sensitive -> DIR unchanged, nothing written inside DIR, "case rule checked: sensitive" printed |
| ALB-050 | `--out` = parent of DIR with other letter case | as ALB-049 |
| ALB-051 | pre-existing `<out>.mgold/marker.txt` and `<out>.mgtmp0/marker.txt`, overwrite export | ok, markers unchanged, target = album files only |
| ALB-052 | after ALB-051, the entries of `<out>`'s parent folder | exactly the entries before the run |
| ALB-053 | `export --out <parent of DIR>/x.mid` is still allowed (a file beside DIR is not "holding" it) | ok |
| ALB-054 | a copy of the workspace inside a folder named `holder.mid`; `export DIR --out <holder.mid> --overwrite` (the `.mid` name passes the format check at ws_cli.cpp:729-734, so the containment check is reached) | refused `ws.cli.inside_workspace`, unchanged |
| ALB-055 | Windows only (printed skip elsewhere): overwrite export while the test holds a file open inside the old target, so setting it aside fails | refused `ws.cli.io` "...nothing was changed"; old target files, `<out>.mgold/marker.txt` and the workspace unchanged; no `<out>.mgtmp-*` left |
| ALB-056 | a copy of the workspace inside a folder `holder`; `candidate export DIR --id any --out holder --overwrite` | refused `ws.cli.inside_workspace` before the store is opened; holder and the workspace unchanged |
| ALB-057 | Linux and macOS (printed skip on Windows and as root): overwrite export where every old file sits under a write-protected sub-folder of the old target, so the final removal fails | exit 0; stderr notice and JSON `old_folder_kept` name `<out>.mgold-<16 hex>`; it holds those old files with the same bytes; target = album files only; workspace unchanged |
| ALB-059 | `--out` = a second path to the parent of DIR (Windows `\\localhost\<drive>$\...`, plus a `subst` row; Linux bind mount as root; else a printed skip naming the form) | refused `ws.cli.inside_workspace`, unchanged; no identity answer for an opened second path fails the case |
| ALB-061 | `--out` = `\\localhost\<drive>$\...` path to an existing folder inside the workspace copy, `--overwrite` (Windows; printed skip elsewhere) | refused `ws.cli.inside_workspace`, every file unchanged |
| ALB-062 | `--out X:\` where `X:` is a free drive letter mapped with `subst` to a scratch folder, `--overwrite` (Windows; printed skip elsewhere) | refused `ws.cli.usage`, scratch folder unchanged, mapping removed |
| ALB-060 | `--out <out>/ --overwrite` (trailing separator) | ok; target = album files only; entries beside the target unchanged |
| ALB-063 | old album plus `mix.wav`, `--overwrite` | refused `ws.cli.exists` naming `mix.wav`; every file of the target unchanged |
| ALB-064 | an exported `.mgl` edited, `--overwrite` | refused `ws.cli.exists` naming that file; unchanged |
| ALB-065 | `manifest.json` removed, `--overwrite` | refused `ws.cli.exists` "no readable album manifest"; unchanged |
| ALB-066 | a `.git` file in the target (a worktree root), `--overwrite` | refused `ws.cli.exists` naming `.git`; unchanged |
| ALB-067 | an unchanged old album, `--overwrite` (with five extra files: names three and "and 2 more" in ALB-063b) | replaced; target = album files only; entries beside it unchanged |
| ALB-068 | no `--overwrite`; the test creates the target while the export waits (`MG_TEST_ALBUM_EXPORT_GATE`) | refused `ws.cli.exists`; the created target and its marker unchanged; no run-owned folder left |
| ALB-058 | `--out` = a link (or junction) to a folder outside DIR, `--overwrite` (printed skip where links cannot be made) | refused `ws.cli.exists`; the link and the folder it points to unchanged; workspace unchanged |

`listen.cli_packet`: `<K>/staging/marker.txt` and `<K>/staging/<first item name>` planted before the first successful build
keep their SHA-256; the packet's manifest equals the run without them. In the failed-render case (`listen.render_failed`) a
planted `staging/marker.txt` in that key folder keeps its SHA-256 and no `staging-*` folder is left (a guard: the old code
passed it too).

### J4721d (FR-015, FR-013 .DS_Store)

| Case | Setup | Expected |
|---|---|---|
| ALB-069 | Windows: an unchanged old album; the test holds one old file open without share-delete during `--overwrite` | exit 0; album in place; `old_folder_kept` named; no `old_files_removed`; every old file with its bytes under the kept name |
| ALB-070 | Windows: `icacls` denies delete on one old file and delete-child on the folder | as ALB-069; the test removes its deny entries before cleaning up |
| ALB-071 | macOS: one old file locked with `chflags uchg` (Linux: printed skip) | as ALB-069 (the Mac's 8-of-9 case); the test unlocks the file before cleaning up |
| ALB-072 | a top-level `.DS_Store` beside an unchanged old album; and beside `mix.wav` | replaced; refused with the `.DS_Store` and `mix.wav` unchanged |
