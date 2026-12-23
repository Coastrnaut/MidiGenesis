# Research: MG-1789

## R1 Where the list comes from
- Decision: `VersionDiff.notes` from the `diffVersions` call that already gives the counts.
- Rationale: FR-005 (list and counts agree by construction); stable note ids already pair moved notes.
- Alternatives considered: `orch::diffNotes` (MG-498) on the two scores: richer labels, but a second comparison whose kinds
  (no `moved`) differ from the counts.

## R2 Bar grid and F1
- Decision: the newer revision's time map for both sides; key (track, onset tick, pitch), multiset; f1 = 2m/(a+b), 1.0 at a=b=0.
- Rationale: one grid makes "same bar" well defined when metres differ; the key follows the e07 onset/pitch F1 of
  `studio smf diff` with the track added so a note moved between tracks is a change.

## R3 Metric registry
- Decision: none. Decision 325 forbids new metric rows; the F1 is a compare field, as in `studio smf diff`.

## R4 Planted faults
- Decision: in the test only (`whole-bar-listing`, `extra-note`), fed to the verdict; no product switch.
