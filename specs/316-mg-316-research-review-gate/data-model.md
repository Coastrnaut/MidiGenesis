# Data model: MG-316

## Source (existing register entry, docs/research/sources.json)

Fields used: id (S###, Round 3 when number >= 300), url, access_date, locator (exact section),
verification_level, limitations, claim, informs. Verified = level is not "bibliographic record".

## Decision (review table "Decision map")

| Field | Rule |
|---|---|
| ID | `D-<section><nn>`, section in 3..6, unique |
| Decision | non-empty statement paraphrasing the plan |
| Sources | one or more `S###` that exist in the register |
| Test hypothesis | non-empty, falsifiable statement |
| Owners | one or more `MG-###` in MG-302..MG-581 |

Section 3 rows: one decision per section-3 table row (13 rows, D-301..D-313), plus general section-3 decisions.

## Co-creation study (review table "Primary music co-creation studies")

Source ID, study design, population/sample, what it supports. The ID must exist, be Round 3 and be verified at
full text, abstract or publisher page; abstract-only studies are allowed but flagged in the independent review.

## URL equivalence (review table "URL equivalences")

Plan URL -> source ID, reason (redirect, version, locale).

## Review finding (review table "Independent review findings")

Finding ID `R-nn`, source ID(s), issue, severity (high/medium/low), resolution.
