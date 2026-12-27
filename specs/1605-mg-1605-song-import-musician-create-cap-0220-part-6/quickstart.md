# Quickstart: MG-1605

1. Build Release (agent slot), then `ctest --preset agent-ninja-release -R "^backlog\.cap_0220\.ac03_import_sections_and_chord_map$"`: passes.
2. Plant: in `estimateSections`, set `parts = {{0, 0}}` after line 224 (the same-music block), so one section `A1` covers all bars. Rebuild, rerun: fails (3-section check).
3. Revert the plant (`git checkout -- src/analysis/import_estimate.cpp`), rebuild, rerun: passes. `git status` shows no source change.

## Result

On the group 6 branch (slot-7, 2026-12-24): with the plant (planted-1605-one-section.patch) the test fails at `CHECK failed: song.sections.size() == 3` (song_open_check.cpp:470); after the revert it passes (group run t7, 147 of 147). The product diff of MG-1605 is empty.
