# Data model: Minor mode on unseen minor plans (MG-2939)

## plans.json (schema `midigenesis.r6.minor_mode_plans.v1`)

| Field | Meaning | Rule |
|-------|---------|------|
| id | plan name | unique |
| rule | `raised_where_asked`, `diatonic_minor`, `tonic_only_allowed` or `diatonic_pitch_set` | one of four |
| raised | `third`, `sixth` or `seventh` | required for raised_where_asked only |
| seeds | [first, last] | 1 <= first <= last, at most 12 seeds |
| plan | song plan JSON (ai::planFromJson schema) | key scale `minor`; harmony per section except the drone |

## Song measure (printed per seed)

seed, shares {third, sixth, seventh} overall and outside, verdict status, reason, realised text, fitness, song hash.

## Pool entry

rank, seed, fitness (6 places), song hash; ordered by fitness descending, then seed ascending.
