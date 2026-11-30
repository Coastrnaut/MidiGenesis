# Research: MG-261 Voice-leading descriptors

| Requested | Closest existing metric | Decision |
|---|---|---|
| assignment cost | `harmony.voice_leading_smoothness` (sorted register pitches, chordal tracks, positional pairing) | add `voice.assignment_cost`: minimal circular pitch-class assignment (octave/permutation/transposition invariant) over the whole-texture sonority stream. Inversion fixture: baseline 4 semitones mean motion, new 0 |
| outer-voice contrary motion | none (`interval.*` read only the melody line) | add `voice.outer_contrary_motion` (lowest vs highest sounding pitch) |
| voice crossing | `arrangement.register_collisions` (proximity within 2 semitones, no order) | add `voice.crossing_rate` (order inversion between tracks ranked by median pitch) |
| spacing | `arrangement.role_separation` (track medians) | add `voice.spacing_wide_rate` (adjacent upper-voice gap > 12 in a sonority) |
| unresolved tendency tones | `harmony.accented_nct_resolution` (non-chord tones) | add `voice.unresolved_tendency` (leading tone up by semitone; dominant seventh down by step) |
| parallel interval rate | none | add `voice.parallel_perfect_rate` (positional voice pairs, interval class 0 or 7 kept under similar motion) |

Decisions:

- **Assignment cost** — Decision: the smaller pitch-class set maps injectively into the larger; unmatched pitch classes of the larger set add the distance to their nearest pitch class in the smaller set; distance = min(|a-b| mod 12, 12 - |a-b| mod 12). Rationale: Tymoczko (S014) treats voice leadings as octave- and permutation-free displacements; nearest-neighbour for extra notes models doubling/splitting. Alternatives: register pitches with Hungarian assignment (sorted pairing is already optimal for L1 on a line with equal sizes, so it would duplicate the baseline); Earth-mover on histograms (harder to explain). Implementation: bitmask DP (C++) vs exhaustive permutations (oracle/test) so the two are algorithmically independent.
- **Sonority stream** — Decision: all pitched tracks, every distinct onset of a note with positive duration, notes sounding at the tick; transitions only where the pitch set changes. Rationale: voice leading is a property of the whole texture; this also separates the metric from the chordal-track baseline.
- **Parallel intervals** — Decision: only between sonorities of equal size; voices paired by register rank; both voices move in the same direction and the interval class (mod 12) is 0 or 7 in both. Denominator: voice-pair transitions where both voices move. Alternatives: track-based voices (skyline only; misses internal voices).
- **Crossing** — Decision: tracks are parts ordered by lower median pitch; equal medians skipped. Rationale: MIDI tracks are the only explicit voice identity available.
- **Tendency tones** — Decision: per-track skyline lines; leading tone = tonic + 11; dominant seventh only when the sounding chord-map chord contains root+4, root+7, root+10. Rationale: Huron (S002) and common-practice pedagogy; small, explainable rule set; minor-key subtonic (tonic+10) is not a leading tone.
- **Style-aware interpretation** — Decision: static advisory table (`common_practice`, `pop_rock`, `electronic`) on normalized values; `interpretMetric` -> below/within/above/unknown; fallback to registry range. Rationale: register (S002, S006, S018) says conventions are style dependent; the table changes interpretation, never values. Calibration deferred to MG-273.
- **Licensing** — independent implementation from definitions; no code from music21 (BSD, still not copied), jSymbolic or IDyOM (GPL).
