# Quickstart: validate the loop time budget

Prerequisites: a configured slot (`cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja`), builds through the build
token (named targets mg_core_tests, mg_studio_tests), tests through the test token with `--timeout 900`, QT_QPA_PLATFORM=offscreen.

1. Core: `ctest --preset agent-ninja-release -R "^backlog\.mg_4649\.core_" --timeout 900`
   Expect each case to print "role_loop_time_check: OK (<case>)": refusal at and over the budget with the provider's count
   unchanged, a send just under it, a single late answer kept (MG-832), the default budget, replayed turns costing no time, a
   clock that goes back.
2. Window: `ctest --preset agent-ninja-release -R "^backlog\.mg_4649\.window_" --timeout 900`
   Expect: a resumed run stopped at a role by time shows the stop sentence of contracts/loop-time-budget.md; reopening the song
   sends nothing; one Resume sends again.
3. Guards: `ctest -R "^(core\.r6_role_late_answer_kept|backlog\.mg_4765\.)"` stay green (MG-832, ruling 412).
