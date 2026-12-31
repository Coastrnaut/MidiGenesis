# Quickstart: A half-typed session limit is never stored as "no limit" (MG-4692)

Prerequisites: a configured Ninja Release tree (`agent-ninja-release`); Qt tests run with `QT_QPA_PLATFORM=offscreen`.

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_studio_tests`
2. Run: `ctest --preset agent-ninja-release -R "backlog\.mg_(4692|4396)\.|mg4318" -j 8`
   Expected: all pass; each mg_4692 case reports the stored limit unchanged and 0 requests at the mock adapter.
3. Plants: apply each plant of plan.md one at a time; the named case turns red.
