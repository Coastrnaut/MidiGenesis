# Quickstart: MG-1422 part 2

Build `mg_core_tests` (agent-ninja-release) and run:

- `ctest --preset agent-ninja-release -R "^core\.analysis\.boundary_novelty_proposals$"` prints
  `boundary_report_check: OK` (planted: no proposal, proposals only at declared bars, excerpt from bar 1).
- `ctest --preset agent-ninja-release -R "^cli\.studio\.album_boundaries$"` prints `album_g147_check: OK boundaries`.

Contract: contracts/studio-album-boundaries.md; data: data-model.md.
