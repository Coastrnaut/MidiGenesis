# Research: RP-200 decisions

## R1 Row source
- Decision: rows 1-12 and their closing receipts come from b103 part 2 §4.3 (6470ba5b5); acceptance values from design
  v6.5 §21 items 1-6 and reviewer groups from §25 (f8ed5578f); predecessor ids from the ledger entry (b148 row 8).
- Rationale: b103 §4.3 is the counted list behind steer §8's "9 FAIL and 3 BLOCKED/UNKNOWN".
- Alternatives: re-deriving rows from `steer-r8-eng-input.md` (not on this branch; b103 already quotes it) - rejected.

## R2 Verdict model
- Decision: three verdicts PASS/FAIL/OPEN, separate reported-state column; only a non-writer reviewer writes PASS/FAIL.
- Rationale: design v6.5 §25 "The writer never reviews" and "prose alone closes nothing".
- Alternatives: carrying b103 FAIL as the verdict - rejected (a report is not a reviewed receipt).

## R3 Hash check method
- Decision: reviewer recomputes `git show <commit>:<path> | sha256sum` for tracked receipts, or `sha256sum <path>` for a
  file the lead names outside git, and records both commit and hash.
- Rationale: read-only, no binary or build is run.
- Alternatives: trusting the lead's hash - rejected.

## R4 Reviewer roles per row
- Decision: map rows to §25 groups: 1 Arm fairness (census) with Q9R for leakage; 2, 3 Arm fairness (EL, RT); 4 Guards
  (RT, ST); 5 Money/V pot (ST, RT); 6, 7, 8 Money (ST, RT, EL); 9 Money (ST); 10 Endpoint (oracle-independence reviewer,
  ST); 11 Endpoint (Q9R, ST); 12 Guards (RT).
- Rationale: §25 assigns each id to exactly one group; F0 rows inherit the group of their subject.

## R5 Location
- Decision: `docs/lab/research-review-audit/rp-200/f0-receipt-review.md`.
- Rationale: research-owned area beside the agents-1210b inputs; not engineering-owned.
