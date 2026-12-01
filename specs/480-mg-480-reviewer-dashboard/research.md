# Research: MG-480 Reviewer dashboard

## Coverage is not quality

- Decision: show review coverage (which sections were reviewed at this version) and measured findings with their
  lists, never a single quality number or percentage.
- Rationale: S866 (Fowler, TestCoverage): coverage is useful for finding what was not examined but says little as a
  numeric statement of how good something is; a target number invites gaming. S807 (reused; People + AI Guidebook:
  explain what the system measured and its limits).
- Alternatives: a "song health" percentage (rejected: implies taste certainty); hiding unmeasured metrics (rejected:
  unknown would read as fine).

## Traceability

- Decision: every count is the size of a listed set of finding or task ids; unresolved findings are re-verified by
  measuring the version again (MG-374 citation check).

## Matching critique rounds

- Decision: metric + kind + track + first bar; values may legitimately differ after edits, so values are not part of
  the match.
