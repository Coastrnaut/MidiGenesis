# Data Model: reference screen of the diversity search

## CompositionSearchOptions additions
- `references`: list of MG-669 screen sources (0..64); empty = no screen.
- `referencePolicy`: `flag` (default) | `exclude`.

## report.reference_screen (only with references)
`{policy, threshold, run_rule_version, references: [label], items: [{id, outcome, max_overlap, run_hit, matched:
[label]}], flagged: [id], excluded: int}`; `items` in final-set order before exclusion.
