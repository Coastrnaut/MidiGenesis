# Quickstart: verify MG-3612

1. Review tables unchanged (SHA-256):
   | File (C:/GIT/MidiGenesis-tmp/f-programme/) | SHA-256 |
   |---|---|
   | F05/review_slice_A.tsv | 4936fa7bb9e70252f7fb791f42e66abd1da4359c1fffde3585b33bdf94f5515f |
   | F05/review_slice_B.tsv | 345089107e543d8260ec56329d6aa2e14591d79638c24d4eef5896770cbb637b |
   | F05/second_review.tsv | 71a2d8bc8f85be5fa1155184c17fe9d89e1671c5bafc1acb4536d3a360f57416 |
   | F05/slice_A_timing.md | 651d3c27ca0c31543d12db822dddff354ae2bf17f0b2b3e9678a750a786346dc |
   | F05/slice_B_timing.md | 076f506fed1c3b65bc45c0b4ef7dc407a5bdfea048053dffc717fb4220dcf03b |
   | F05/F05-summary.md | 5b43898ac383f6bdb4e8c453f0fa6e6ca554e00efe973b68184253e5556131ea |
2. Join the two slices: 292 rows, 292 distinct IDs equal to the census; dispositions 167 / 101 / 14 / 10.
3. second_review.tsv: every defect and claim-overstated ID present with a verdict.
4. `ctest --preset agent-ninja-release -R "^catalog\.(f05_defect_regressions|f09_matrix)$"` passes;
   `defects` reports 30 checks, 0 failures; tests/catalog/verification-exceptions.json has `"exceptions": []`.

## Re-verification (2026-12-18, slot-6, feat/mg-3612-3614)

Base: proto/1217 04e217e1b, Release build. `/speckit-converge` found no gaps, and tasks.md is unchanged (T001-T014 hold).

Results:
- `catalog.f05_defect_regressions` passes: 30 checks, 0 failures.
- `catalog.f09_matrix` passes, and the matrix is fresh.
- tests/catalog/verification-exceptions.json has an empty `exceptions` list.
- The private F05 files (slices, second review, summary) exist under MidiGenesis-tmp/f-programme/F05. None of them is tracked in git.

Since the F04 census, MG-3643 added seq_recurrence. It is outside this review's 292 IDs and has no independent review row.
