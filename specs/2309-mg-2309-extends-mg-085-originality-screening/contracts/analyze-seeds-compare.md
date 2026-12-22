# Contract: studio analyze seeds --compare

- `studio analyze seeds --spec PLAN --n N [--compare PLAN2[,PLAN3...]]`; `compare` 1..7 MGL plans.
- Refusals before any realisation, exit 2, checked in this order: more than 7 entries; then a non-MGL entry (`studio.usage.spec_format`); an entry equal to the spec or repeated, more than 7 entries, or plans times N over 64 (`studio.usage.compare`). A plan that cannot be read: today's error and exit.
- Result: today's keys unchanged and, only with `--compare`, `distance_comparison` (data-model.md).
- Without `--compare`: output byte-identical to today's.
