# Research: RP-251

- Decision: read paper text at research/paper HEAD (0aac34f8d), code and ledger at local main (6bd28209f).
  Rationale: research/paper is ahead of main for docs/lab/paper (argument-node qualifier edits only); main is the
  code of record. Alternatives: main for both (would miss newer paper wording).
- Decision: raw result files (x3/x4/x567 results) are not on disk; numbers are checked against
  `docs/lab/paper/adversarial-review.md` (recorded matches against the hashed files) and `experiments.md`.
  Rationale: read-only, no reruns allowed. Alternative: rerun (forbidden: no binaries).
- Decision: pinned-build statements close when `docs/lab/round6/paper-code-mismatches.md` records the later change
  (clarification 2). Rationale: paper pin decision; post-pin fixes go to that table.
- Decision: a cited file present only on an unmerged branch is noted, not counted as removal.
