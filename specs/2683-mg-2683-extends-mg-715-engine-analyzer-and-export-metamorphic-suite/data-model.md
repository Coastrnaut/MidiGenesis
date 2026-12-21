# Data model: Whole-song key metamorphic suite (MG-2683)

## Song pair (pairs.json, schema `midigenesis.r6.metamorphic_song_pairs.v1`)

| Field | Meaning | Rule |
|-------|---------|------|
| id | pair name | unique |
| preset | song engine preset id | must exist (else compose error, run fails) |
| seed | song seed | same for both keys |
| key_a, key_b | {tonic 0..11, scale} | same scale; key_b.tonic = key_a.tonic + shift mod 12 (else `pairs.bad_key`) |
| shift | key distance in semitones | -6..6, non-zero |

## Verdict row (verdicts.json, schema `midigenesis.r6.metamorphic_verdicts.v1`, suite `song`)

Component `<pair id> / <track name>`; relation one of `song_transpose_equivariant`, `drums_fixed_across_keys`,
`guitar_range_both_keys`; verdict, cases, applied, inapplicable, counterexample and, on an exempt row, `exemption`
{reason, bound, bound_verdict, bound_violation?}. Rules of MG-715 apply (holds / fails / not_checkable).

## Song exemption (fixed table in the program)

| Field | Meaning |
|-------|---------|
| component | pair id and track name |
| reason | why the track does not move exactly |
| bound kind | grid_range or pitch_class |
| low, high / octaves | the range or the octave limit of the bound |

Audit: an unexplained failure, a stale exemption (the row holds), an exemption naming no row and a bound violation fail.
