# rr-s11: missing and partly done ideas

Slice rr-s11 (docs/lab/paper/tools and docs/lab/paper/v2, 17 files at pin f91f77541). One file (deviation-log.md) is
deferred as outcome-bearing; R-IDEA-31109 comes from its first 30 lines only.

## Generating and hearing music

- R-IDEA-31116 (missing): most engines ignore the seed, so "another take" gives the same notes. A musician needs
  seed-sensitive engines or a clear note that a part is fixed.
- R-IDEA-31117 (missing): no option realises a song without the boundary-aware transition material, so the same plan
  cannot be heard with and without transitions.
- R-IDEA-31119 (partly done): ranking candidate plans exists in `studio lab rank` and offline best-of-n in
  `studio auto`. The AI route has no way to ask for k plans and keep the ranked best as a candidate.

## Study design

- R-IDEA-31118 (partly done): roles against a single agent at matched spend is designed (paid supplement, CS-7), but
  the RC1 runs are exploratory, so no claim-grade answer exists yet.
- R-IDEA-31120 (missing): bench runs its arms in blocks, so provider drift is mixed with the arm. It needs a seeded
  interleaved order per brief.

## Reporting and research tooling

- R-IDEA-31113 (partly done): the seven row classes and the balance line are written rules applied by hand. No tool
  assigns classes from result files and attempt logs.
- R-IDEA-31115 (partly done): the "no pooling across segments" rule is written and applied by hand. No report tool
  refuses an average that crosses the five settings.
- R-IDEA-31108 (missing): the frozen Paper v2 grading rules are applied by filling a worksheet by hand. A small
  command could compute every grade from the pack and diff it against the worksheet.
- R-IDEA-31106 (missing): integrate.py prints "Duplicate study within a reason: 0" from a constant it never computes.
