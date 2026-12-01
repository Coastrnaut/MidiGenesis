# MG-373 evidence (agent worktree, light checks per round-3 rules)

- red-build.log / red-phase.log: the check compiled against a stub and failed (core.parallel_roles_standalone).
- release-build.log / release-ctest.log: Release; ctest -R "parallel_roles|candidate_store|result_ingestion|orchestration_tasks" -E "^test_": 4/4 passed (MG-358/362/363 regressions included; the Qt test executables of those features were not built here).
- core-build.log / core-ctest.log: Qt-free core preset (Debug): core.parallel_roles_standalone passed.
- source-revision.txt: the commit the logs were produced on top of (plus the feature files of this commit).
- Debug (Qt) build not run by the agent (owner speed rule); the lead gate and CI compile Debug.
- Mock providers only; no real provider was contacted; no speed-up is claimed (timing not measured).
