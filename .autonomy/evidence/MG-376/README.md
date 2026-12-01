# MG-376 evidence (agent worktree, light checks per round-3 rules)

- red-build.log / red-phase.log: the gate compiled against stub helpers and failed (core.session_gate_standalone, test_session_gate_sqlite).
- release-build.log / release-ctest.log: Release; ctest -R "session_gate|core.guided_mode|core.collaborative_mode|core.autonomous_mode|core.pause_resume|core.cancellation|retry_policy_standalone": 8/8 passed (MG-367..372 regressions included).
- core-build.log / core-ctest.log: Qt-free core preset (Debug): session_gate, durable_critique, retry_policy 3/3 passed.
- source-revision.txt: the commit the logs were produced on top of (plus the feature files of this commit).
- Scope: guided, collaborative and autonomous modes; memory store and a real SQLite file (real close and reopen, plus a
  read-only second instance). A "crash" drops every service with no shutdown step; the process-kill matrix is MG-339/MG-346.
- No provider object was constructed; the dispatched request used a no-op sender; nothing left the process.
- Debug (Qt) build left to the lead gate and CI (owner speed rule).
