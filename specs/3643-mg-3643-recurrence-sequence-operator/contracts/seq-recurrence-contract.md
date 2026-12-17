# Contract: catalogue engine `seq_recurrence`

| field | value |
|---|---|
| id | `seq_recurrence` (version 1) |
| category / roles | melody / Lead |
| provenance | Melodic sequence (real and tonal sequence, standard harmony texts); original implementation |
| seed policy | open (cell drawn from the seed) |

| param | unit | min | max | default | integer |
|---|---|---|---|---|---|
| seq_step | scale degrees | 1 | 3 | 1 | yes |
| ascending | switch 0/1 | 0 | 1 | 0 | yes |
| statements | count (statements per phrase) | 2 | 6 | 4 | yes |
| statement_beats | beats | 2 | 8 | 4 | yes |
| variety | count (distinct interval sizes) | 3 | 4 | 3 | yes |

Output guarantees: every note in the context scale and in [low, high]; onsets inside the span; deterministic for
(input, params, seed). Refusal: `seq_recurrence.register` when no octave placement of a statement fits the register.

CTest names: `catalog.mg3643_seq_recurrence_in_key`, `catalog.mg3643_seq_recurrence_replay`,
`catalog.mg3643_seq_recurrence_fixtures`.
