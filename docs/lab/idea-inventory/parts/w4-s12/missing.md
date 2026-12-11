# w4-s12 missing and partly-done ideas (C15.json and C16.json under docs/lab/paper/evidence/literature/, pin f91f77541)

## Chord fit and tonal measures
- R-IDEA-21200 (partly done): bands come from literature numbers that often use a different measure (melody at onset vs all parts on the beat); no like-for-like flag per band.
- R-IDEA-21201 (missing): no melody-only chord-tone ratio and no non-chord-tone type labels; the all-parts ratio is inflated by accompaniment chord tones.
- R-IDEA-21202 (missing): no recomputation against note-inferred chord labels, so circularity of plan-label measures is unchecked.
- R-IDEA-21209 (partly done): the 12-TET and functional-tonality scope of these measures is stated in prose but not as a per-metric flag that the diagnosis honours.

## Motifs, recurrence and form
- R-IDEA-21204 (partly done): within a song, theme_recurrence counts tagged notes, not realised intervals; the development detector is not used there.
- R-IDEA-21206 (partly done): loop-versus-form discrimination is labelled unvalidated; planted loop tests are still pending in E04.
- R-IDEA-21205 (partly done): typicality pressure from bands, gates and ranking has no novelty counterweight in the reviser and is unmeasured.

## Parts, register and coordination
- R-IDEA-21207 (missing): no bounded-vs-unbounded study of whether range bounds reduce collisions and crossings.
- R-IDEA-21210 (missing): pitched percussion (808 kick) tuning against bass and key is not checked.
- R-IDEA-21216 (partly done): cross-part metrics lack shuffled-pairing and real-music references and the rule-conformance label.

## Expression, export and parameters
- R-IDEA-21211 (partly done): truncation warnings exist, but the planner is not told each parameter's effective levels.
- R-IDEA-21213 (partly done): pressure is in the score and export but not expressible in MGL; MPE and expression-event measurement are absent.
- R-IDEA-21215 (partly done): same-pitch overlaps are resolved at export rather than in the score.

## Style ranges and timing feel
- R-IDEA-21218 (partly done): genre tempo ranges are hand-set strings without sources or validation; in-piece tempo drift is not considered.
- R-IDEA-21219 (partly done): swing is a fixed 2:1 shape scaled by amount, with no tempo dependence and no systematic soloist-delay feel.
