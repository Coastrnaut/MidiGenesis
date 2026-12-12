# Quickstart: MG-1063 validation

From the slot root, through the build and test tokens (see CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release -j 8` (after `cmake --preset windows-msvc-ninja` when new
   sources were added).
2. Run: `ctest --preset agent-ninja-release -R "^core\.rhythm_guide$" -j 8 --timeout 900` -> `rhythm_guide_check: OK`.
3. Regression: `ctest ... -R "bass|song|engine|golden|^(governance|docs)\."`.

Expected: the swing hand table, the shared/complementary hand table, the displaced finding, the energy/space
comparison, 10 pinned default hashes and the coordinated final-event lock all pass.
