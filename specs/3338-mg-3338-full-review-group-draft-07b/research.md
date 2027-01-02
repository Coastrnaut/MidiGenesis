# Research: Mark an intended reprise (MG-3338)

## R1 Where the mark lives
- Decision: in the album (optional `reprise_marks`), like `relations` (MG-759) and `lane_layout` (MG-3542).
- Rationale: the guard reads the album; a mark is an album-level statement about two songs; written only when set keeps
  old albums' bytes.
- Alternatives: a side file beside the album (not versioned with it); bible motifs (already exist, but force the person
  to name the passage as a motif).

## R2 How a mark is checked
- Decision: two tests, both required: the marked passages alone reach the span threshold of the flagging
  representation, and masking them removes the covered flags.
- Rationale: the first proves the passages share the material; the second proves the mark covers what was flagged.
- Alternatives: trust the mark (rejected: AC-2); only the masking test (a mark over a whole song would always pass).

## R3 Span boundaries
- Decision (corrected 2027-01-01, research's reading ZAA): guard spans are sections (or 8-bar spans), so a flagged span may
  be longer than the marked passage. A flag is covered when it is no longer raised once the passages' notes are out.
- Rationale: the guard's spans are its unit of evidence; what a mark leaves in a span is
  compared again, so a mark never clears material outside its passages.
