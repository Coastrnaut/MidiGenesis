# MG-372 evidence (agent worktree, light checks per round-3 rules)

- red-build.log / red-phase.log: tests compiled against a stub, both failed (core.retry_policy_standalone, test_retry_policy_sqlite).
- release-build.log / release-ctest.log: Release build of the targets; ctest -R "retry_policy|workspace_inflight|workspace_intent|workspace_budget_link|failover_policy|budget_link_sqlite": 7/7 passed (MG-177/340/341/485/493 regressions included).
- core-configure.log / core-build.log / core-ctest.log: Qt-free core preset (Debug): retry_policy + workspace_inflight 2/2 passed.
- source-revision.txt: the commit the logs were produced on top of (plus the uncommitted feature files of this commit).
- Debug (Qt) build not run by the agent (owner speed rule); the lead gate and CI compile Debug.
- Mock providers only; no real provider was contacted.
- core-configure.log: the local user-profile path of the Python interpreter is redacted as <user-profile>.
- release-ctest-session.log / core-ctest-session.log: after merging MG-367..371, session integration (keepTaskStatus, admission, cancellation) added: 7/7 Release and 1/1 core passed.
