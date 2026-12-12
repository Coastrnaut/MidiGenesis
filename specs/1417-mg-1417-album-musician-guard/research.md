# Research: Undeclared cross-track links in the album check

## R0 (amendment 2026-12-12). One measure

- Decision: figures, hold-out and link count come from MG-1234 (`mg::analysis::albumLinks`); R1-R3 below are kept as
  the history of the first version and are superseded where they differ.
- Rationale: lead decision of 17:58; two link counts for one album would disagree (interval-only against interval and
  timing class) and confuse readers.
- Alternatives: keep the interval-only figures (rejected by the lead); move MG-1234 into composer (outside the lane).

## R1. Which notes are searched

- Decision: the MG-695/MG-630 search lines (`searchLines`): one line per non-drum track, the highest note at each
  onset, onset order.
- Rationale: the declared motif search reads exactly these lines, so "declared" and "undeclared" are measured on the
  same material and a declared figure can be recognised by the same intervals.
- Alternatives: every voice of every chord (counts harmony doublings as links); the MG-617 song melody only (misses
  links carried by bass or inner lines).

## R2. Figure length

- Decision: six notes, five intervals.
- Rationale: the MG-695 duplication screen uses the MG-743 interval representation with n 6; one figure length across
  the album checks. Shorter figures (3-4 notes) are shared by almost any two tonal songs and would make the count
  meaningless; longer ones miss real links.
- Alternatives: the declared motif's own length (no length when nothing is declared); a range of lengths (double
  counts nested figures).

## R3. Declared versus undeclared

- Decision: declared when a declared form's intervals contain the figure as a contiguous run, or the figure contains
  the whole form (four forms, as MG-695).
- Rationale: covers motifs longer and shorter than six notes without a similarity threshold; a partial overlap stays
  undeclared (spec clarification).
- Alternatives: a similarity score with a threshold (needs calibration this check has no data for).

## R4. Descriptor, not guard

- Decision: no pass/fail item, no change to `outcome` or to autonomous album scoring.
- Rationale: the feature asks for a count so a link is not invisible; whether a shared figure is wanted is the
  musician's call. Keeping the items unchanged keeps recorded album runs reproducible.

## R5. Where the CLI wiring lives

- Decision: request it from the CLI lane (lane rule); this lane provides `albumLinks` and `albumLinksToJson`.
