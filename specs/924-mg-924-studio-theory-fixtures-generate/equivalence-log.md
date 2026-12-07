# Equivalence log: MG-924 (studio theory fixtures generate, version 1)

Run on branch feat/mg-924-926-theory-fixtures at 3a01fe2ce (Windows x64, agent-ninja-release), 2026-12-07.

| Check | Reference | Result |
|-------|-----------|--------|
| dev split, 4 threads | tests/r6/theory/fixtures/dev (1,605 files) | 1,605 of 1,605 byte-identical |
| dev sha256 per file | manifest dev.files | all equal |
| dev set hash | manifest dev.set_sha256 | 61e52317dcfd850d8a33cc810c4432455f67d97066928f13f321324e7494a285, equal |
| dev split, 1 thread vs 4 | same build | identical |
| test split groups | manifest test.groups (40) | 40 of 40 equal (file count and set hash), 36,264 files |
| test set hash | manifest test.set_sha256 | 63c80fb46b551dd72143c334ea0b73c184af42ccd3751bd0e63ffc199ddd1a23, equal |
| planted flipped byte in a test file | its group hash | detected |
| CLI, both hosts | manifest | midigenesis_ws and midigenesis_studio_core give the same result; written files match the manifest |

Tests: core.r7_theory_fixtures_v1 (both splits, about 36 s) and cli.r7_theory_fixtures_generate (passed). Inputs were
the committed fixtures, the frozen definitions and regenerated output only.

Final merge of main: 525262341. Full Release ctest (agent-ninja-release, through the build token) after that merge: 1729 of 1729 passed (8 reported as skipped by their own guards), 3224 s.
