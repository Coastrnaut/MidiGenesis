# Research: MG-3007

- R1 Count. Decision: recompute the unweighted shared n-gram count per match (weight 1 in the same sum as MG-1242). Rationale: the MG-085 match keeps only the share; the count is its numerator, so `shared / reference n-grams = overlap` is checkable. Alternative: change MG-085 (rejected: passed feature, detector version would change).
- R2 Clip notes. Decision: copy notes as stored in the song, not the screen's grid lines. Rationale: "unquantised events playable"; the 480-per-quarter grid is only for comparison.
- R3 Hand-offs. Decision: every track the passage lists keeps its own notes and name in the clip. Rationale: a line that passes between instruments plays as in the song.
- R4 Note source. Decision: the bundle screens `heard` only with the new option, so old bundles stay identical. Alternative: always screen `heard` (rejected: changes existing bundle output when muted tracks are excluded).
- R5 CHART: not involved; the screen's outcome rules are unchanged.
