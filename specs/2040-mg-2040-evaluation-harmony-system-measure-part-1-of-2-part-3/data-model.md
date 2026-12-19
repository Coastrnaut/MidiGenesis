# Data Model: MG-2040

## Key adherence item (unchanged shape)

| Field | Meaning |
|-------|---------|
| name | "key" |
| requested | "<tonic> <scale>" of the brief |
| actual | estimated key text first, then the declared key marked "not used" (R2) |
| hard | true |
| satisfied | true only when the notes-only verdict status is "met" |

States of the verdict: met -> satisfied; violated, ambiguous (tie, third_poor), not_estimable (empty,
flat_distribution) -> not satisfied.
