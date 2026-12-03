# Research: Whole-melody metrics

## R1 Which tracks are the melody
- Decision: all Lead-role tracks; else non-Bass theme-tagged tracks; else old highest-mean fallback with a note.
- Rationale: matches the lab's choice of tracks in build.py (the H/E melody tracks); the cinematic H song (no lead,
  BRASS/STRINGS theme tracks) is only reproducible by using theme tags (MG-615 tags THEME notes).
- Alternatives: a plan keyword to mark melody tracks (new grammar, out of scope); Lead+Brass+Winds roles (misses the
  STRINGS theme tracks, includes accompaniment brass).

## R2 Same ids or new ids
- Decision: keep the metric ids, change the line (scope says "instead of the first LEAD track").
- Rationale: single-lead songs (all baseline fixtures, generated songs) are unchanged; one authority for all families.
- Alternatives: parallel `melody.whole.*` metrics (duplicate authority, the composite would still read the verse).

## R3 Per-section scores
- Decision: not built (non-goal); acceptance requires whole-song numbers.

## R4 Override theme precedence
- Decision: override THEME beats track ENGINE in its section; override ENGINE+THEME → engine, noted.
- Rationale: the more specific statement wins; mirrors the track-level ENGINE-over-THEME rule within one block.

## R5 Range above two octaves
- Decision: keep the 0..1 clamp of range_usage; raw semitones in the explanation.
