# Research: MG-223 Motivic transformation library

Concepts only; no code or melodies consulted or copied.

| Transform | Decision | Source concept | Identity |
|---|---|---|---|
| Interval expansion | scale degree intervals by f in [1,4], round half away from zero | Schoenberg, *Fundamentals of Musical Composition* (1967), motive variation by interval change | f = 1 is identity; contour signs preserved |
| Interval contraction | f in [0.25,1]; non-zero stays >= 1 | same | f = 1 identity; signs preserved; no new repeats |
| Pitch rotation | rotate degree order among unlocked notes | serial rotation (Krenek), cyclic permutation | rotation by n is identity; degree multiset preserved |
| Rhythmic rotation | rotate (gap, duration) pairs | isorhythmic talea rotation (concept) | rotation by n is identity; gap multiset and span preserved |
| Fragmentation | contiguous sub-motif rebased to 0 | Schoenberg/Caplin liquidation and fragmentation | fragment(0, n) is identity |
| Recombination | head(a) + tail(b) keeping b's junction interval | motive combination (Schoenberg) | recombine(m, m, k, k) = m |
| Interpolation | stepwise passing degrees inside leaps, inside the earlier note's gap | passing-tone diminution (Aldwell & Schachter) | stepwise motif unchanged; originals preserved |
| Metric displacement | cyclic shift within the span | metric displacement (Krebs 1999, *Fantasy Pieces*) | offset 0 or span is identity |
| Rational augmentation | onsets/durations/span x p/q, exact ticks | proportional augmentation (mensural practice) | p/q = 1 identity; inverse by q/p diminution |
| Rational diminution | x p/q (p <= q), exact, >= 30 ticks | same | p/q = 1 identity |
| Progressive rhythm | gaps scaled linearly 1 -> f (written-out rit./accel.) | written-out tempo modification | f = 1 identity |
| Metric reinterpretation | accents at group starts of a new grouping | hemiola / additive regrouping (Krebs; aksak) | idempotent; pitches and timing unchanged |

Lock handling: generic guard (locked input note must reappear identically) instead of per-transform
special cases, except pitch/dynamics transforms which skip locked notes (useful partial edit).
Alternatives considered: silently skipping locked notes in timing transforms (rejected: would
produce overlaps or silently break the transform).
