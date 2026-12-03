# MG-629 Album layer: evidence

Source revision: implementation commit `890b8c2e3eb376d0c647855f56d0f482adfd20aa` on branch feat/mg-629-album-layer (slot-1), built 2026-12-03.
Spec: specs/629-mg-629-album-layer/. Logs below are raw tool output (user-profile paths redacted).

| log | what | result |
|---|---|---|
| red-phase.log | core.album and workspace.album_cli against stub implementations, before the code | both failed (ws.album.unimplemented; unknown command 'album') |
| configure.log, build-release.log | `cmake --preset windows-msvc`, full `cmake --build --preset windows-msvc-release -j 16` | exit 0, 0 compiler warnings (/W4 /WX) |
| ctest-release-targeted.log | `ctest --preset windows-msvc-release -R "^(core\.album\|workspace\.album_cli)$"` | 2/2 passed |
| ctest-release-regression.log | Release core.album, workspace.album_cli, workspace CLI tests, core.workspace_*, core.standalone, core.mgl_standalone, governance.*, docs.* (159 tests) | 155/159 passed; the 4 failures are governance.round3_migration_negative, governance.round4_migration_negative, governance.ledger_extend_negative and governance.handoff_negative (ledger/handoff checks, known to fail on main after the Round 5 ledger extension; this feature changes no ledger, handoff or governance file) |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core: `cmake --preset windows-msvc-core`, `windows-msvc-core-release` build, `ctest -R "^core\."` | exit 0, 0 warnings, 257/257 passed (includes core.album) |

## What the tests show

- core.album (Qt-free, every preset): strict `mg.album/1` schema with 30 negative cases; canonical round trip of
  the 4-track fixture (bytes and SHA-256); keys and key flow; readings (bar-weighted plan ENERGY, notes per second,
  mean velocity, combined energy); every classic-v1 rule including the margin cases built from the P0 numbers;
  sequencing of the fixture from all 24 input orders gives the hand-computed oracle order ignition, long-watch,
  squall-line, first-light (key flow 1); 10-track local search; 8-track exhaustive sequencing 0.006 s (Release);
  AlbumService over the memory store (first revision, reopen round trip, stale, no-op, malformed token, assistant
  refused, unknown branch, reason too long, invalid album, read-only, failed store commit, history); add-track stores
  the song version and the album revision together and a stale album token rolls back the song version (only the
  branch record remains); measured readings of the compiled P0 plans (plan energy 0.821/0.465/0.779/0.517, notes/s
  22.63/12.85/22.42/11.24, matching P0's 22.6/12.9/22.4/11.2) sequence to the same order and pass the arc check;
  export bundle (4 .mid read back with equal note counts, 4 .mgl re-parse, manifest hashes); tampered revision
  detected (ws.album.corrupt).
- workspace.album_cli (real midigenesis_ws + SQLite store, non-ASCII path): set, 4 x add-track, sequence preview
  (nothing stored) and apply (stale base exit 7), check (pass, readings and margin), history, separate-process round
  trip with hash = SHA-256 of canonical bytes, export (9 files, manifest hashes match, SMF headers), export inside the
  workspace and onto an existing folder refused, --overwrite replaces exactly, no temporary folders left.

## Limitations

- The export clean-up after a failure part-way through writing (the temporary sibling folder is removed and the
  target is untouched) is implemented in src/cli_ws/ws_cli.cpp but not fault-injected by a test (T018).
- Readings and the arc check are guards, not judgements of quality; nobody listened to the fixture album.
- One album per workspace; no studio UI and no MCP album tools (non-goals of this feature).
- No Debug build or Debug tests were run here (agent speed rules); the lead gate and CI build Debug.
