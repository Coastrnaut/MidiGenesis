# Contract: docs/lab/paper/v2 deliverables

| File | Must contain | Checked by |
|---|---|---|
| decision-rules.md | date 2026-12-05; rule ids; effect per outcome class (support after Holm, support failing after Holm, null, contrary, not_estimable, not_run, fallback, non-contrast weights, listing-only, optional arm, conflicts, E39 label, E26 mismatch); reason grade and claim aggregation; deviation procedure; freeze statement | review checklist; helper reproduction 20/20 |
| regrade-worksheet.csv | 80 rows; columns: reason, claim, direct, counted, conceded, design_property, reason_grade_now, claim_grade_now, class, family_entries, listing_entries, family, support_predicate, rules, outcome columns (empty), grade_if_support, grade_if_null, grade_if_contrary, grade_if_not_run, reason_grade_after (empty), claim_grade_after (empty) | helper: row count, ids C01-R1..C20-R4 once each |
| regrade-worksheet.md | the same rows grouped by claim, plus the claim-level "best and worst reachable grade" | review |
| sections-5-7-draft.md | sections 5 (results per entry), 6 (regrade), 7 (discussion); numbers only as `{{...}}`; per contrast entry branches support / support-not-after-Holm / null / contrary / not_estimable / not_run; per non-contrast entry pass / fail / not_run | helper: branch count; placeholder set |
| placeholders.md | one row per token: token, schema root, field, producer (entry or feature), used in | helper: set equality with the draft |
| redteam-brief.md, factcheck-brief.md | inputs, blinding, method, outputs, pass criteria, forbidden actions | review |
| README.md | contents; order of use after R6-090; tail effort; conservative rulings R-1..R-n | review |
| deviation-log.md | header and format only; no entries | review |
