# Data model: RP-240

- **Outcome line** (`docs/lab/paper/findings/RP-240-outcomes.tsv`): `row_key` (equal to the findings row_key),
  `outcome` (closed | proposed | reopened | owner), `evidence` (file:line or recorded result path with figures),
  `note` (ask id A/B/C, owner question id Q-A/B/C, or a short reason). Tabs separate columns; no tabs inside cells.
- **Proposed ask**: id (A, B, C), file:line, change, acceptance test (research.md §3).
- **Owner question**: id (Q-A, Q-B, Q-C), question text, cost (research.md §4).
- **Rule** (rules file): number, imperative line, `Why:`, `From:` (at most 3 row_keys or a count).
