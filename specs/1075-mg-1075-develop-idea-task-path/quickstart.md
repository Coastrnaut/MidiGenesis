# Quickstart: validate MG-1075

1. Build (token): `cmake --build --preset agent-ninja-release -j 8`.
2. `ctest --preset agent-ninja-release -R "^(core\.develop_idea|test_develop_idea_task_path)$" -j 8 --timeout 900`
   with `MG_DEVELOP_IDEA_REPORT=build/logs/mg1075-develop-idea.json`.
3. Expect: pass; log `hook.equal_after_accept == hook.notes`, `hook.equal_after_undo == hook.notes`,
   `stale.refused` and `stale.song_unchanged` true, pointer and outbound 0, human fields "not evaluated".
4. Logs: build/logs/r8-ct-1075.log.
