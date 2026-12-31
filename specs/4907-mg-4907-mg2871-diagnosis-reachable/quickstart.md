# Quickstart: MG-4907

1. Build `mg_core_tests`, `midigenesis` and `mg_qt_tests` through the build token.
2. Run through the test token: `ctest --preset agent-ninja-release -R "^(backlog\.mg4907\..*|cli\.mg4907_replies|backlog\.mg2871\..*|test_real_validation_.*)$" -j 8`
   (stand-in answers only; `MG_NO_LIVE_CALLS=1`).
3. Never start `mg_real_run` for this feature.

Expected: all green; the planted run folders give the lines of [contracts/replies.md](contracts/replies.md).
