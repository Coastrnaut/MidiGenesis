# RESUME (MG-2968) - delete in the last commit of this id

Done: specify, clarify, plan, checklist (0 open), tasks, analyze, implement T001-T007 (journey program and registration).
Open: T008 build + targeted tests, then speckit-converge. Stopped because build-tokens/QUIET appeared (gate hold).

Build (slot root):
  cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja   (already re-run after the new files)
  cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests
Tests: scratchpad/slot7-g027/t7.cmd (regex: backlog.r8_174., core.mg2447_, workspace.switch_journey, test_workspace_atomic,
  governance.workspace_fault_oracle, core.workspace_atomic_standalone, core.workspace_branch_switch_standalone,
  governance.interface_index, governance.r6_test_honesty).
Known: last build failed only in mg2447_lost_save_check.cpp (`*svc` on a Result), fixed to `svc.value()`, not yet rebuilt.
The SQLite programs mg2447_atomic_components.cpp and mg2968_switch_journey.cpp have not compiled yet (build stopped first).
