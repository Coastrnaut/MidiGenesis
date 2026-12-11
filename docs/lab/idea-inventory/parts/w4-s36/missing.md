# w4-s36 missing and partly-done ideas (red-team screening C16-R2, C16, C17)

## Cross-part relations and timing
- R-IDEA-23600 (partly done): cross-part metrics need shuffled-pairing and human-reference baselines; only raw kick-bass alignment exists.
- R-IDEA-23601 (partly done): cross-part timing targets should be role-dependent two-sided ranges, not "more aligned is better".
- R-IDEA-23603 (partly done): drums should read the bass and other parts' onsets; fills exist, conditioning does not.
- R-IDEA-23604 (partly done): humanisation should follow phrase and role with tempo-dependent swing, kept small; today it is random jitter plus fixed swing.

## Style and genre
- R-IDEA-23605 (missing): no way to blend two styles in one brief; genre labels are fuzzy in practice.
- R-IDEA-23606 (partly done): reference sets used for bands are not audited for duplicates and mislabels.

## Structure, repetition and tension
- R-IDEA-23607 (partly done): no structureness indicator on output beside a human reference or learned generators.
- R-IDEA-23609 (partly done): tonal tension exists; no multi-feature tension measure checked against the plan curve.
- R-IDEA-23611 (partly done): recurrence ceiling exists; planned returns are not separated from degenerate loops.
- R-IDEA-23612 (partly done): repetition is pooled over tracks; no lead-versus-accompaniment split.
- R-IDEA-23613 (partly done): only ENERGY ramps per bar; no bar-range density or polyphony targets.

## Output and export
- R-IDEA-23608 (partly done): output never says MIDI carries no timbre; the sound depends on the renderer.
- R-IDEA-23615 (partly done): the copy screen is unweighted and uncalibrated.
