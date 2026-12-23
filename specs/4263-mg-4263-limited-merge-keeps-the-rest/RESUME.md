# MG-4263 resume note (2026-12-23, builds held by the lead until about 09:30)

State at f14ace4e39 (+ includes 9c2e77b685, not rebuilt): reader C's faults 1-6 and smaller points written with red tests
first, then fixed. Build green; 155/155 targeted tests green at f7bb5c324d (regex
`^core\.(workspace|selective|mg4263|r6_studio)|merge|promot|backlog\.mg4263|backlog\.mg4159|plan_bridge|storage_budget|candidate`).
Two existing selective-merge cases changed by the new rule (research.md table). Converge table: tasks.md Phase 10, gaps
T038-T044 plus open T016, T018, T020, T023, T025-T027, T029. No task box ticked yet.

Plants: 10 run one by one (all red as expected except f3/f6 not run). For one build: the scratch patch
mg4263_plants.patch (11 switches, MG4263_PLANT=<name>) and plants_once.sh in the agent's scratch folder slot1-g147;
run plants_once.sh when the lead allows builds, then tick boxes from its logs.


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
- Surveys (5d757bebc0, research.md): every place that states an exit code for a missing merge scope (now exit 2
  ws.merge.scope, before exit 7 nothing_taken; README sentence added), and every test that reads merge parents (none
  expects two parents after a limited merge; none changed).
- T003/T017 (8ea111770f): tests/core_standalone/merge_rest_check.cpp, core.mg4263.merge_rest (registered in
  tests/workspace_alternatives.cmake): an older program's record; StagedMerge::earlierPartial and unclear.
- T019 (9a20f7ea09): olderPartial() and its use in stageMerge (base0, rest, decided, unclear; ws.merge.nothing lifted only
  when a rest or an unclear item exists). Cost: one pass over the versions per stage (noted in the code).
- Reply fields earlier_partial and unclear (5625c9a6c8).
- T005/T012 (92964fb5ba): the window names the rest, the earlier-partial and unclear items before Merge; window test
  limitedThenWhole registered as backlog.mg4263.ac01_window (tests/qt/CMakeLists.txt).
- T013-T015 (114af68d30): mergeValueFingerprint, StagedMerge::keptHashes and decidedEarlier, merge.decided written by a
  partial merge and read by stageMerge, reply field decided_earlier, merge.decided excluded from settings;
  checkDecidedStays in merge_rest_check.cpp.

Next, in order:
1. After batch Q's gate: `git merge main` (one go), configure (CMake files changed), build
   `midigenesis_ws mg_core_tests mg_studio_tests` and the core_standalone targets of the two checks through the token
   (SLOTS=5, -j 5); fix compile errors.
2. Run: backlog.mg4263.*, the plan bridge and storage budget core checks, backlog.mg4159.*, core.r6_studio_branch,
   gui.merge.*, the selective acceptance and candidate promotion checks. Watch for: tests that expect two parents after a
   --track/--bars merge (now one parent when a rest stays), and MG-4159 reports that now also name notes outside_scope.
3. Remaining code: T016 (partial acceptance writes merge.decided for kept conflicts, selective_acceptance.cpp), T018
   (ac05 CLI on an old-style workspace), T020 (window: leaving an earlier_partial item out again = decided), T023, T025
   (merge.decided out of exported .mgproj), T026, T027, T029. Known limit of T019 to check in the run: an old whole-song
   merge answered take_base would show as unclear (asked).
4. Bind MG-4263 (T001) when the lead says; tick a task only after a build has shown it.
