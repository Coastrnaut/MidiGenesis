# Research: MG-226 Voice-leading optimization

Concepts only; no code, voicings or progressions copied. All thresholds and penalties are original choices.

1. **Parsimonious voice-leading and voice-leading distance** (Cohn 1998; Tymoczko 2011, *A Geometry of Music*): smooth voice-leading minimises the total distance moved by the voices; for sets of points on a line, the crossing-free (monotone) matching minimises the sum of absolute displacements. Decision: movement = sum |a_i - b_i| over sorted voicings; the assignment oracle checks every permutation to confirm the matching is minimal. Limitation: L1 distance is one of several plausible metrics.
2. **Shortest paths / dynamic programming** (Bellman 1957): the minimum-cost voicing sequence through a layered graph is found exactly by Viterbi-style DP. Decision: exact DP over chord events with a fixed seeded first voicing. Limitation: global optimality is only with respect to the stated objective.
3. **Assignment and bottleneck assignment problems** (Kuhn 1955, Hungarian method; Gross 1959, bottleneck assignment): optimal matching of old to new voices. Decision: per-change greedy argmin over all valid next voicings of (largest single-voice move, total move) under the best matching; for N <= 5 enumerating all matchings is exact and cheap, so no Hungarian implementation is needed. Finding during implementation: plain total-movement local optimality also held for the existing deterministic `pad_voice_led` on triad progressions; the bottleneck criterion is musically motivated (no voice makes a large move) but overlaps with `pad_voice_led` on three of four contexts, so distinctness is shown across the four valid contexts.
4. **Common-tone retention** (traditional harmony pedagogy, e.g. the "keep common tones" rule taught in four-part writing texts): shared pitch classes are held in the same voice. Decision: hard rule plus a merged held note.
5. **Contrary outer voices** (four-part writing pedagogy; Fux's preference for contrary motion): outer voices moving in the same direction are avoided here as an original strict rule; oblique motion is allowed with a penalty.
6. **Low-interval limits and register** (orchestration and keyboard voicing pedagogy): close intervals in a low register sound muddy. Decision: original threshold MIDI 52 with a minimum gap of 7 semitones; a target mean pitch from a register fraction.
7. **Spacing** (open versus close position): Decision: target span round((N-1) x (4 + 3 x spacing)).

Alternatives considered: weighted multi-criteria search with learned weights (rejected: needs a corpus); integer programming solvers (rejected: new dependency, unnecessary for <= 4,000 states).

Provenance: concepts are textbook or published academic ideas; no artist or song is imitated.
