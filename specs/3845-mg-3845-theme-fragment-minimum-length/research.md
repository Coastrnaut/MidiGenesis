# Research: MG-3845

## R1: The minimum
- Decision: min(n - 1, max(3, ceil(3n/4), caller minimum)) for a theme of n notes (n = 5 gives 4).
- Rationale: the MG-3046 near-miss distractor holds the theme's first three notes, so 3 is not enough; no distractor
  holds 4 consecutive theme intervals. 3/4 scales with longer themes. Capped at n - 1 because a fragment has fewer than
  all notes.
- Alternatives: a fixed 3 (still matches the near miss); n - 1 always (too strict for long themes, an 12-note theme
  would need 11); rejected.

## R2: Versioning
- Decision: explicit report version argument (default 1) and report fields; v2 schema literal; a `changes` array names
  "MG-3845: fragments need at least N of M theme notes (version 1: 2)".
- Rationale: keeps every v1 caller and every stored v1 report as is (FR-003).
- Change of 2026-12-31: for n <= 3 the minimum is n. The cap n - 1 gave 2, a single interval: the theme C E G in quarters found four
  fragments in the unrelated line D F A G B A C B.
