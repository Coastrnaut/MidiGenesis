# Data model: MG-3717

- **section_families[]** (per song): section (from 1), name, first_bar (from 1), bars, families[6]: {family, score |
  null, terms[]: {metric, score | null, direction "raise" (lower side) | "lower" (upper side)}} in rules order.
- **low_sections[]** (per song): {family, family_score, section, name, first_bar, bars, score, v1_score (check, V4
  only; may be null), terms[]: {metric, score, direction}} with terms below 1, lowest first (rules order on ties).
