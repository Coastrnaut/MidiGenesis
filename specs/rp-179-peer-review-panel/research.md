# Research decisions: RP-179

## D1 Search order: citation chase before keyword search
- Decision: each reviewer first lists works citing its claims' heaviest counted links (filter `cites:<id>`, newest
  first, 0.0001 USD per page), then runs at most 15 keyword searches (0.001 USD each).
- Rationale: later disputes, replications and newer results cite the original work; the chase is ten times cheaper
  and directly targeted. Keyword searches cover what nothing cited.
- Alternatives: keyword search only (what the red teams did; costly and already done); Semantic Scholar (blocked).

## D2 Budget
- Decision: pass cap 0.60 USD, per reviewer 0.10 USD, floor 0.03 USD of the daily key budget, measured from the
  `X-RateLimit-Cost-USD` and `X-RateLimit-Remaining-USD` response headers.
- Rationale: on 2026-12-04 about 0.21 USD remained of the day with a reset at midnight UTC; the cap leaves at least
  0.40 USD of the next day for other research.
- Alternatives: one reviewer at a time (slower, same cost); no cap (violates "use wisely").

## D3 Counting rule unchanged
- Decision: a new link counts only through an independent review-round15 entry, read by integrate.py like earlier
  rounds; reviewers never edit claim files.
- Rationale: keeps the paper's existing evidence standard and its audit trail.

## D4 Simulated panel disclosed
- Decision: the manuscript says the panel was simulated by AI agents from fields' viewpoints and does not replace a
  real review.
- Rationale: honesty about method; the paper's AI-assistance statement already covers agent use.

## D5 Grading rubric
- Decision: A-D rubric of the spec Clarifications, applied by the lead before the pass from current files and after
  integration; reviewers propose a grade for each claim they cover, the lead records both.
