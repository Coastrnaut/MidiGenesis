# Quickstart: see the bar settle

Prerequisites: a configured `windows-msvc-ninja` tree (agent presets), Qt's bin folder on PATH, the test token.

1. Build the runner that holds the test (named target, through the build token; `test_status_bar_settles` itself is an
   object library inside `mg_studio_tests`):
   `cmake -P cmake/build_token.cmake -- cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release --target mg_studio_tests -j 3`
2. Run it offscreen with a bound:
   `QT_QPA_PLATFORM=offscreen ctest --preset agent-ninja-release -R "^(test_status_bar_settles|backlog\.mg_5287\..*)$" --timeout 900`
3. Expected before the repair: the counting checks fail with a count in the thousands (red), the text checks pass.
4. Expected after the repair: every slot passes; the test bar is laid out at most once a second, the studio window's bar
   at most 5 times and all its widgets together at most 10 times (the green run of 12-28 counted 0 everywhere).

The slots, in contracts/status-bar-fit.md terms: `settlesAtSeveralWidths` (rules 2-7 at wide, a little too narrow, much
too narrow and 420 px), `settlesAfterATextChange`, `settlesWithLongerWords`, `settlesBackToWide`, `refitsOnEachTrigger` (rule 8), `studioWindowSettles`.
