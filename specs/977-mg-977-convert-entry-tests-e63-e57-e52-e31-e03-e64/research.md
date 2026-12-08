# Research: MG-977 conversion decisions

R1-R7 of MG-976 (`specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/research.md`) apply unchanged: one C++
program per entry (T1), kit-built run folders (O10), real-shaped fixtures on D inputs registered for regeneration, the
constant-override rule (override file; speed-only uses the registered value; behaviour via planted inputs; else residual),
the raise-record comparison (type name declared), dry runs as runner subprocesses under the Qt guard (T4), and the OK/FAIL
lines. Entry-specific decisions:

## R8. E63 sealed briefs
- Decision: the "sealed briefs never read" case uses a steps.json with `context.problem` "holdout not verified" (the step
  list's verdict on a stand-in root without an unseal record) and asserts not_estimable with no recorded call; the dry run
  uses `tests/r6/holdout` stand-in plant_unsealed as today.
- Rationale: 6.3 holdout rule (stand-in only); the C++ analysis never touches the holdout (lookup stays in the step list).

## R9. E52 key estimation calls
- Decision: fixtures follow the M2 batch design: one `theory key --batch` envelope per estimator (kk, temperley) captured
  on dev passages, and one `as` call fixture with exit 2 `key.unknown_option`; the call map (old per-passage calls to new
  batch calls) is taken from the M2 equivalence report.
- Note for the lead: M2 data model `files[].name, group, sha256` vs emitter `files` count and `groups{}` (Edge Cases).

## R10. E31 links command
- Decision: no real-shaped links fixture exists (command absent on main); the blocker path is real-shaped (catalog without
  `album links`), the `rate_over_chance`/`contour_over_chance` cases are planted (P) and labelled "emitter absent".

## R11. E03 and E64 SMF inputs
- Decision: smf dump and SMF fixtures are captured on dev genre fixtures; expected note values are hand-written from the
  pinned bytes (never re-derived by smf.cpp), satisfying T1's SMF rule.

## R12. E57 random plans
- Decision: the random-plans step output (`steps/random-plans.json`, `steps/random-SEED-NNNN.mgl`) is produced by the step
  command inside the test from listed inputs; the attempt loop's recorded snapshot and adherence fixtures are fed per
  attempt.

## Decision 2026-12-08: planted run folders built at test time

- Decision: build each planted run folder in the C++ test (tests/harness/entry_run.h) rather than committing captured
  run folders. Rationale: the expected values stay hand-written beside the inputs that give them, no large fixture trees,
  and nothing is captured through the code under test. Alternative rejected: capturing the old Sim through
  tests/r6/runner/entry_sim.py into committed bundles (opaque provenance, thousands of files for E02).
