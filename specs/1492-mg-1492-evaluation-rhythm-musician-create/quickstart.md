# Quickstart: MG-1492

`ctest --preset agent-ninja-release -R "^backlog\.cap_0161\.ac01_drum_fill_last_bar_only$"`

The test previews a fill in bar 4 of a waltz, checks that only the drum notes of that bar differ, keeps the change and
undoes it, and discards the preview with `edit.undo`. Contract: [contracts/rhythm-apply-fill.md](contracts/rhythm-apply-fill.md).

## Results (2026-12-21, slot 1, Release build)

- The test passes.
- Fail check: with the fill starting one bar earlier (bars 3 to 4) the test fails at the first bar it reads, actual 3,
  expected 4. Restored, it passes.
- After merging main 343fd9281c the MCP tests pass with it.
