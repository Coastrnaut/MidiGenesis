# Evidence: MG-1962 (2026-12-22, slot 6, branch feat/r7-g050-mgl)

Build: `cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis` (through the build token), rc 0.

Tests: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "lint|fixit|pickup|theme|upbeat|anacrus"`:
100% tests passed out of 44, among them `mgl.lint_pickup` (new), `core.mgl_lint`, `core.r6_mgl_fixits`,
`core.r6_mgl_fixits_no_new_errors`, the `cli.mgl_lint_*` goldens, `core.mgl_guide_examples_lint`,
`mgl.served_guide_examples_lint_clean` and the MG-1478 `mgl.theme.*upbeat*` tests. No golden file changed.

Planted fault (the upbeat counted in the bars): before the fix the binary of this slot printed, for the US1 example,
`warning lint.theme.bar_sum: THEME M lasts 5/4 whole notes, which is not a whole number of 1-whole-note bars`; that is the
finding `mgl.lint_pickup` refuses (its first two checks). After the fix: `lint p1.mgl errors=0 warnings=0 notes=0`.
The test also pins the old message of a theme without upbeat and the new words for a short pickup theme.

Converge (2026-12-22): converged; FR-001..FR-007 and SC-001..SC-004 met, 0 findings, tasks.md unchanged.
