# Research: MG-248 Expression generation

Expression is generated as deterministic rules applied to a base line, in the spirit of rule-based performance
systems. All rules, constants and the implementation are original; no performer, recording or method is imitated. No
new source was needed; existing register entries for MG-248 are used.

## Sources (register; feature map MG-248: S026, S027)

| Id | Source | Used for |
|---|---|---|
| S026 | Friberg, Bresin, Sundberg (2006), KTH rule system (existing) | register decision followed: expression as independent deterministic rules (phrasing, articulation, ensemble timing) applied to a score; here one rule per strategy with fixed quantities |
| S027 | Todd (1992), phrase dynamics (existing) | context: dynamics tied to phrase structure; here a linear rise per two-bar phrase rather than an arch |

## Decisions

1. **Base line reproduced from the stream** so lifecycle preservation is an exact equality (pitches, order, count).
2. **Timing as note positions**, not tempo-map changes; bar lines are fixed points so global duration is preserved exactly.
3. **Maps**: ritardando w(x) = x / 2 + x^2 / 2 (slope 1/2 -> 3/2); rubato piecewise linear with r in {0.1, 0.2, 0.3} (first half stretched, second compressed by the same time).
4. **Dynamics**: crescendo 56 -> 104 per two-bar phrase; accents 60 + 12 w + 12 for melodic peaks.
5. **Ensemble**: shared +-d deviations (d = beat / 16) on non-bar-line beats for both voices; bar lines realign.
6. **Comparators**: `gv_accent_redistribution`, `gv_push_pull`, `gv_swing_curve`, `ne_delayed_climax`, `contour_arch`, `riser_build`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Phrase crescendo | loudness grows through each phrase | two-bar phrases, 56-104 linear |
| Cadence ritardando | slowing into phrase ends | every fourth and last bar, quadratic map |
| Articulation contrast | alternating connected and detached bars | half-slot staccato, last bar legato |
| Accent shaping | metric and melodic accents | weights 12 per level, +12 peaks |
| Rubato compensation | robbed time repaid within the bar | r set, half-bar pivot |
| Ensemble timing | two voices move together off the grid | d = beat / 16, random signs |

No aesthetic or perceptual claim; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; nothing copied.
