# MG-374 evidence (agent worktree, light checks per round-3 rules)

- red-build.log / red-phase.log: the check compiled against a stub and failed (core.durable_critique_standalone).
- release-build.log / release-ctest.log: Release; ctest -R "durable_critique|core.orchestration_standalone|core.candidate_store|parallel_roles": 4/4 passed (MG-219 orchestration, MG-363 and MG-373 regressions included).
- core-build.log / core-ctest.log: Qt-free core preset (Debug): core.durable_critique_standalone passed.
- source-revision.txt: the commit the logs were produced on top of (plus the feature files of this commit).
- Limitation: the read-only refusal of DurableCritiqueLoop::run is a code-path check only (it precedes every write); an empty read-only memory store cannot host a workspace service, so no executable test covers it here.
- Debug (Qt) build not run by the agent (owner speed rule); the lead gate and CI compile Debug.
- Offline MG-216/217/219 roles and scripted mock providers only; no real provider was contacted. Values are symbolic measurements, not judgements of quality or taste; no listening was performed.
