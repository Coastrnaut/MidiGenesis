# Quickstart: MG-1121 validation (own build tree, per landing wave)

1. `ctest -R "^governance\.r8_outline_census$"` -> pass on every wave (self-test plants 3 defects first).
2. Six reader tests of MG-1115..MG-1120 -> pass on the wave commit.
3. After the last wave, enable and run `governance.r8_paper_final_set` -> 17 + 2 paths, 8 records byte-identical, `deviations.md` prefix-equal.
4. Waves with hash-pinned deletions: `governance.r8_locator_rows` (MG-1123) -> every deleted pinned file resolves.
