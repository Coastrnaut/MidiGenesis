# Research: MG-3844

## R1: Leave notes out last, keep every choice
- Decision: keep `themeSections`, `recurTheme`, its random stream, the span erase, groove, humanization and the ids;
  after the ids, leave out the theme-track notes in theme sections below the threshold.
- Rationale: humanization (rhythm_arrangement.cpp `humanize`) draws a carried timing offset and velocity/gate values
  note by note along a track, so removing notes before it changes every later note of the theme track; the id loop
  numbers notes track by track, so removing earlier shifts later tracks' ids. Leaving out last keeps FR-002/FR-003.
- Alternatives: filtering the recurrence notes before humanization (shifts later theme-track notes); removing quiet
  sections from `themeSections` (changes the random sequence); re-choosing fill sections (moves the theme); rejected.

## R2: Reproduction of old packages
- Decision (revised 2026-12-21, owner rule "new songs only" of MG-1544): stored requests record the new rule as
  `themeEntryEnergy: true`; a missing key means the earlier route; no fallback in `reproduce`.
- Rationale: a stored request or package made before MG-3844 must replay byte-identically, and only new songs get the
  rule. Rejected: the earlier "key only when on" plus a reproduce fallback, which made old stored requests take the new
  route on regenerate.

## R3: Which section a note belongs to
- Decision: the MG-2964 rule in both the engine and the check: the section that holds start + 1/8 beat; a note after
  the end belongs to the last section. Only theme sections below the threshold are touched, so a note that humanization
  pushes across a boundary into a quiet non-theme section is left alone (none occur in the default songs: MG-2964 checks
  that).
