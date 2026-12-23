# Research: MG-1958

## Decision 1: where the counts live
- Decision: a `counts` member of the loop run, computed at finish from the run's steps.
- Rationale: the steps already record every refusal (repair code, re-check broken, recurrence over the ceiling), so the
  counts cannot drift from them; every caller (studio, tests, experiments) gets them.
- Alternatives: counting in the studio CLI only (other callers would miss them); a separate decision-log record
  (duplicates the run_end summary).

## Decision 2: what "refused" counts
- Decision: an iteration counts once when its repair step has a code (refused by the repair, a lock or exclusion, a span
  leak, a malformed provider plan) or its re-check step has a code (broken earlier constraint, recurrence guard).
  A selection that keeps the draft ("not_better") is not a refusal.
- Rationale: matches the loop's own refusal codes; "not better" is a comparison result.

## Decision 3: the repeat-fail rule
- Decision: `StopRules.repeatFail` (optional, 2..64). The loop passes `repeatFailures` in the stop progress: the number
  of most recent consecutive iterations that located the same fault (check id, track, bars) and kept no candidate.
  The rule fires when `repeatFailures >= repeatFail`, after every existing rule.
- Rationale: off by default and last in order, so runs without it are byte-identical in outcome and steps.
- Alternatives: a separate stop policy class (callers would lose the other rules); counting any failure regardless of
  fault (stops runs that make progress elsewhere).

## Decision 4: the brief id
- Decision: a caller label `LoopOptions.briefId`; `auto run` passes the SHA-256 hex of the brief file text, or of the plan
  (or mock script) file text without a brief.
- Rationale: the core has no canonical brief serialisation; the file bytes identify the brief the person gave.

## Decision 5: limit stops
- Decision: outcomes max_iterations, budget_requests, budget_seconds, budget_cost and budget_evaluations are limit stops.
- Rationale: these are the loop bound and the budget rules; satisfied, patience, cancelled, repeat_fail and the
  plan/provider outcomes are not limits.
