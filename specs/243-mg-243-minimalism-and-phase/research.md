# Research: MG-243 Minimalism and phase

All cells are seeded and original; the transformations are generic process techniques. No named composer's work is
imitated, no pattern is copied and no score or recording is used. No new source was needed; the existing register
entries for MG-243 are used as context only.

## Sources (register; feature map MG-243: S021, S058, S059)

| Id | Source | Used for |
|---|---|---|
| S058 | Cohn (1992), transpositional combination of beat-class sets in phase-shifting music (existing) | the beat-class view of phasing: a cell as a set of slots mod N and an offset that returns to 0 after N shifts (the bounded phase cycle) |
| S059 | Reich (2002), Writings on Music, incl. "Music as a Gradual Process" (existing) | the general idea of an audible, deterministic gradual process; no work, pattern or parameter taken from it |
| S021 | Toussaint (2005) (existing) | context only: rhythm as residues on a cycle; not used for a parameter |

## Decisions

1. **Additive process** as staged prefix growth with two repetitions per stage, then the full cell; distinct from the
   existing `additive_process` (single repetition, restart, quarter notes). Alternative: growth by filling rests
   (rejected: mirrors the subtractive strategy).
2. **Subtractive process** as nested removal of one slot per bar (replaced by rests) in a seeded order, cycle N bars.
   Alternative: suffix shrinking (rejected: a reversed additive process).
3. **Gradual phase shift** as alternating locked and drift bars; in a drift bar the upper voice plays N + 1 evenly
   spaced notes (integer ticks) and so gains one slot. Distinct from `phasing_process`, which jumps one step per bar.
   Voices are separated by rank parity, so they never sound the same pitch at the same time.
4. **Rhythmic permutation** through lexicographic successors of the duration multiset (always at least two distinct
   values); cycle length = number of distinct permutations.
5. **Register accumulation** of parallel layers two scale ranks apart, one per bar, saturating at J + 1 layers.
6. **Comparators**: `additive_process`, `phasing_process`, `isorhythm`, `rg_additive_grouping`,
   `motif_rhythm_rotation`, `ax_phase_shift`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Additive | the figure is revealed note by note before repeating whole | two repetitions per stage; L in 4-6 |
| Subtractive | the figure thins to a single note, then returns complete | removal order; one slot per bar |
| Phase shift | two copies drift apart through every offset and lock again | locked/drift alternation; one rank apart |
| Permutation | constant pitches against a changing rhythmic order | parts 1-3; lexicographic order |
| Accumulation | the texture thickens in parallel thirds-like layers | layer step of two ranks; at most four layers |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; generic techniques; nothing copied.
