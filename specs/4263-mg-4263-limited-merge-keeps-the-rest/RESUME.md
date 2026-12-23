# MG-4263 resume note (2026-12-23 ~01:25 EST)

Branch fix/mg-4263-limited-merge from 2545c2dbc6 (not merged with main yet). Spec Kit through analyze done; implement
started. Nothing is built or run yet (batch Q's gate). Every task box is still open.

Written, not compiled:
- T024 (2c89f3d6a5): sameMusic leaves merge.numbers and merge.decided out; checkMergeMemoryKeepsAttached
  (tests/core_standalone/workspace_plan_bridge_check.cpp). Merging fix/lyric-fit will conflict in plan_bridge.h's
  sameMusic comment (one line); the .cpp helper sits apart from MG-4123's lines.
- T002/T004/T009/T010 (db18bf9c1f): tests/cli/studio/branch/merge_rest.cmake, backlog.mg4263.ac01/ac02/ac04 registered
  in tests/cli/CMakeLists.txt (parse-checked with cmake -P only).
- T006/T007/T022 in one commit (58568685c4): StagedMerge::rest and partial(), the whole-song comparison in stageMerge,
  commitMerge -> DocumentBridge::partialMerge (one parent, kind approval, decision merge, scope "partial-merge <version>
  ..."), merge.numbers entry for the draft, reply field `partial`, cleanup reason rest_not_merged.
- T021 core part (112f5a8c8b): checkPartialMergeKeepsDraft in tests/core_standalone/workspace_storage_budget_check.cpp.
- T011 (158f75f112): ws.merge.scope for a missing track or bars (exit 2, existing usage mapping), names it.
- T008 (f193b47c16): a limited promotion with a rest uses partialMerge too (candidate_promotion.cpp).

Next, in order:
1. After batch Q's gate: `git merge main` (one go), configure (CMake files changed), build
   `midigenesis_ws mg_core_tests mg_studio_tests` and the core_standalone targets of the two checks through the token
   (SLOTS=5, -j 5); fix compile errors.
2. Run: backlog.mg4263.*, the plan bridge and storage budget core checks, backlog.mg4159.*, core.r6_studio_branch,
   gui.merge.*, the selective acceptance and candidate promotion checks. Watch for: tests that expect two parents after a
   --track/--bars merge (now one parent when a rest stays), and MG-4159 reports that now also name notes outside_scope.
3. Remaining code: T014/T015/T016 merge.decided (write the sha256 of the draft's stored form for each conflict kept in a
   partial merge; read it in stageMerge, list decided_earlier), T013 test; T017-T020 older workspaces (D4) with T003's
   old-style fixture; T005/T012/T020 window; T023, T025, T026, T027, T029.
4. Bind MG-4263 (T001) when the lead says; tick a task only after a build has shown it.
