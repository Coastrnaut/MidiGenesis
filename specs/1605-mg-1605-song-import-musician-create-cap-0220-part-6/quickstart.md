# Quickstart: MG-1605

1. Build Release (agent slot), then `ctest --preset agent-ninja-release -R "^backlog\.cap_0220\.ac03_import_sections_and_chord_map$"`: passes.
2. Plant: in `estimateSections`, replace the loop's result with one section `A1` from bar 0 over all bars. Rebuild, rerun: fails (3-section check).
3. Revert the plant (`git checkout -- src/analysis/import_estimate.cpp`), rebuild, rerun: passes. `git status` shows no source change.
