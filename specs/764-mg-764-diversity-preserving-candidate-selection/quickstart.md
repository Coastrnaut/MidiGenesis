# Quickstart: Diversity-preserving candidate selection (MG-764)

From the slot root, through the build token (see CLAUDE.md slot rules):

1. Build Release: `cmake --build --preset agent-ninja-release -j 8`
2. Count check: `ctest --preset agent-ninja-release -N -R ^core\.r6_auto_select_` -> Total Tests: 2
3. Run: `ctest --preset agent-ninja-release -R ^core\.r6_auto_select_ --output-on-failure`

Expected: `core.r6_auto_select_archive` prints per pool the archive size, the best revision first and the largest kept
similarity (< 0.6); `core.r6_auto_select_guard` prints the planted exploit's recurrence and its rejection code
`orch.auto.select.recurrence`. Offline, 0 USD.
