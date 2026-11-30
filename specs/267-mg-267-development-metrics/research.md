# Research: MG-267 Development metrics

| Requested | Closest existing metric | Decision |
|---|---|---|
| motif edit distance | none (`melody.phrase_development`: positional equality of 2-bar segments) | `development.motif_edit_distance`: mean Levenshtein distance of later cells to the opening motif |
| transformation diversity | none | `development.transformation_diversity`: distinct classes among repeat, augmentation, diminution, inversion, retrograde, retrograde inversion, variation |
| thematic return timing | `longform.theme_recurrence` (sections containing a motif-tagged note) | `development.thematic_return_timing`: mean gap between exact (transposed) returns of the motif, quarter notes |
| melodic novelty ratio | `melody.motif_recurrence` (share of recurring 4-grams) | `development.novelty_ratio`: share of later 4-interval windows never heard before (order-sensitive: first occurrence counts as new) |
| repetition balance | `longform.repetition_balance` (exact one-bar track patterns) | `development.repetition_balance`: 4r(1-r), r = share of cells related to the motif |

## Sources (register IDs)

- **S017 Caplin 1998** - basic idea, repetition and continuation vocabulary (concepts only).
- **S011 Herremans & Chew 2019** - repeated patterns as structural constraints in generated music; their
  Section 7.3 reports experts criticising weak development, motivating a development descriptor.
- Transformation classes (inversion, retrograde, retrograde inversion, augmentation, diminution) are
  textbook motivic technique (also used conceptually by MG-223); Levenshtein distance is classic public
  algorithmics. No code or corpus reused.
- Limitations: one motif (the opening cell) only; cell alignment is fixed to multiples of four intervals,
  so a transform starting off the grid is "other" (returns use sliding search and still find exact ones);
  repetition balance encodes the common "unity and variety" convention, not an evidence-based optimum
  (calibration MG-273).

## Decisions

- **Opening cell as the motif** rather than declared motifs: works for imported MIDI without metadata.
- **Class priority** repeat/augmentation/diminution > inversion > retrograde > retrograde inversion >
  variation > other (deterministic for palindromic motifs).
- **Balance as conformance**: it is the only metric with an implied preference (even mix); declared as such.

## Worked values (independent scratch script)

Developed fixture (motif +2 +2 -4 +7 in eighths, then repeat, inversion, retrograde, retrograde inversion,
augmentation (quarters), diminution (sixteenths), variation +2 +2 -4 +5, other +1 +1 +1 +1): edit distances
0, 4, 4, 4, 0, 0, 1, 4 -> 17/8 = 2.125; diversity 7; motif at 0, 960, 4800, 6720 ticks -> gaps 2, 8, 4 ->
14/3 quarter notes; novelty 23/32; r = 7/8 -> balance 0.4375. Shuffled control (onsets kept, pitch of note i taken from note perm[i], perm = 0 13 27 5 31 19 2 36 8 22 15
33 1 29 11 24 6 35 17 3 26 10 32 20 7 14 30 4 23 12 34 18 9 28 16 25 21; analysis U1): edit distance 31/8 = 3.875, diversity 0, no return (unknown), novelty 1, balance 0.
