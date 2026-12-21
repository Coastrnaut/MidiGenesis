# MG-2012 results (2026-12-21, slot 8, Release Ninja build)

- `backlog.cap_0437.ac01_choose_diverse_candidate_archive` (candidate_archive_check): pass. Six candidates (A, A
  transposed, B, B plus one note, C, D): kept A, B, C, D; every kept pair 0.185 (recomputed in the test, below 0.8);
  A' left out like A at 1.000, B' like B at 0.941; threshold 1 leaves out only A'; each member opens on its own draft
  branch with the record's revision and content hash; a moved draft branch is left out with `content`; no events
  written; 100 candidates in 113 ms.
- Planted fault: the similarity step skipped. Result: `kept 6, left out 0` and
  `CHECK failed: A.members.size() == 4 && A.leftOut.size() == 2`. Reverted.
- Area run (23 tests: core.candidate*, core.note_diff, diversity and fingerprint tests, governance.interface_index,
  governance.r6_test_honesty, cmake-script policy): pass after regenerating the interface index (it now lists MG-2218's
  `actionRollSoundCues`).
- Goldens: none changed.
- Convergence T007: two candidates without a fingerprint on a song without notes: one kept, the other left out as
  similar at 1.0 (pass).
- Open point: the `not_draft` reason has no fixture (a stored candidate always has a draft branch); the code path is
  plain and reviewed.
