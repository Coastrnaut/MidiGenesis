# dr-s18 missing and partly-done ideas

Slice: docs/lab/paper/redteam-register.json (direct read at f91f77541, lines 1-6757). The file is a generated, report-only literature register for the paper; it holds no run results and names no musician-facing product behaviour, so every row below concerns paper evidence bookkeeping.

## Review status of contrary sources
- R-IDEA-41801 (partly done): reviewers flagged stale 'awaiting re-review' strings in round 5, but 55 entries (C06, C09, C11, C20) still carry them and 13 lit-sweep entries stay 'unreviewed'; most stances are null.

## Register hygiene checks
- R-IDEA-41802 (missing): the same source can appear two or three times under one scope (C07-R3, C07 displaced, C16-R1, C16-R2, C16-R3) and the builder does not flag it.
- R-IDEA-41803 (partly done): work keys are only lowercased, so one work can sit under an arXiv key and an arXiv DOI (or venue DOI, ACL id, Zenodo version) at once.

## Literature versus own evidence
- R-IDEA-41804 (missing): the project's own X7 experiment is listed as a contrary "work" in C14-R1 with no marker separating it from published literature.
