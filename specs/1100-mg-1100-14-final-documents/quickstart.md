# Quickstart: MG-1100 (after the next RC and X06)

1. `cmake -DSELF_TEST=ON -P cmake/docs_commands.cmake`: every planted case fails as expected.
2. On the qualified candidate: run the command check over README.md and the five checked volumes; expect
   `failed=0`.
3. Run MG-1053's count check: total at most 39, MG-1100's new files at most 9.
4. Run MG-1052's docs-absent candidate: build and required tests pass with `docs/` removed (no product read).
