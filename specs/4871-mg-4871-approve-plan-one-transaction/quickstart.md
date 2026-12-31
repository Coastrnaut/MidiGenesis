# Quickstart: MG-4871

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests`
2. Core: `ctest --preset agent-ninja-release -R "core\.(llm_song_plan|plan_adopt)"`. Expect:
   - the approval with a failure at each commit index stores nothing;
   - approving again yields one plan and one session;
   - resumeApproved returns the same session, and has_run is returned after a task starts.
3. Window (offscreen): `TestAiSongFlow::approvalFailureStoresNothing` and `TestAiSongFlow::startGenerationAfterReopen`.
   Expect the texts of contracts/approve-plan.md, one session, and zero requests from the approval.
4. Plant: restore the old separate commits (see MidiGenesis-tmp/spec-handover/mg-4871/plant.md). Step 2 goes red;
   restore, and it is green again.
