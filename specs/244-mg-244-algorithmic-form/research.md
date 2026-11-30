# Research: MG-244 Algorithmic form

Themes, episodes and grounds are seeded and original; the forms are general, long-established section schemes
described here in simplified bar-level versions. No score, recording or corpus is used and no work is quoted. No new
source was needed; existing register entries for MG-244 are used as context.

## Sources (register; feature map MG-244: S009, S011, S017, S053, S058, S059, S062)

| Id | Source | Used for |
|---|---|---|
| S017 | Caplin (1998), Classical Form (existing) | context for formal functions (exposition, development, recapitulation; return of the main theme); MG-244 uses a simplified, explicitly labelled "sonata-inspired" bar plan, not Caplin's theory |
| S011 | Herremans and Chew (2019), MorpheuS (existing) | context: repetition structure treated as hard constraints; here every return is an exact, tested repeat |
| S053 | Prusinkiewicz (1986) (existing) | context: rule-generated form with exact expected lengths, as in the exact-duration checks |
| S009, S058, S059, S062 | existing | not used for a parameter (energy and process concerns belong to MG-243 / MG-245) |

## Decisions

1. **Unit of form = one bar.** Rationale: exact duration and theme return become per-bar equalities that hold for any
   K >= 5. Alternative: multi-bar themes (rejected for this feature: plan length would constrain K).
2. **Duration-preserving transformations only** (transpose, invert in the band, retrograde, upper-neighbour
   ornament, half-bar fragment twice, division), so every bar still covers exactly N half beats.
3. **Contrast by band**: episodes and inner arch sections live in the contrast band above the theme band, making
   "contrast" checkable (min rank above the refrain's max rank).
4. **Sonata-inspired plan**: P, S(+4), development of a sequenced half-bar fragment (+4, +3, +2, +1, ...), P, S(home).
   The +4-rank transposition stands in for the dominant region; no modulation is attempted (non-goal).
5. **Passacaglia vs ground bass**: passacaglia keeps the ground literally and adds a voice whose density rises by one
   note per bar; ground bass is a single voice in which the ground itself is divided progressively while keeping
   every ground onset.
6. **Comparators**: `phrase_rounded`, `motif_repetition`, `motif_sequence_down`, `call_response`, `bass_pedal`,
   `gc_spanning_tree_form`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Rondo | recurring refrain with contrasting episodes | one-bar sections; two episodes; final double refrain for even K |
| Variation set | theme heard through exact transformations | the order of the four variations |
| Arch | symmetric return of every section | contrast band for inner sections |
| Sonata-inspired | statement, development by fragmentation and sequence, return with the second theme at home | +4 ranks as "dominant region"; one-bar themes |
| Passacaglia | constant ground under a growing texture | density schedule i + 1 |
| Ground bass | the ground stays audible at its onsets while being elaborated | neighbour division pattern; level cap 3 |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; nothing copied.
