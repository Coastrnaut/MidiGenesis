# Status: RP-168 claims-versus-code delta audit

- State: implemented (doc-only); awaiting lead merge and commit.
- Audited commit: origin/main fc24fa1b3ec5e9866cad51fb10817fb62dc1747c (git fetch 2026-12-03; git show / git grep only).
- Output: docs/lab/eng-support/claims-code-delta.md.
- Part 1: 17 items re-checked: 4 fixed (2, 6, 14, 17), 9 partly fixed (3, 5, 8, 9, 10, 11, 12, 16, 23), 4 open (1, 13, 15; 19 open in code but the paper is already right).
- Part 2: 10 new findings (4 paper-relevant, 4 user-visible/wording, 2 cosmetic); all 7 search areas covered.
- Spec Kit: specify, clarify (2 self-answered), plan, checklist, tasks, analyze (0 critical), implement, converge.
- Checklists: requirements.md 16/16, audit.md 17/17; 0 unticked.
- Tasks: T001-T007 done.
- Deviations: contracts/ not written (the harness refused a file under contracts/); the report contract is in plan.md.
  One read-only `gh run list` was run (no finding depends on it).
- Files touched: only docs/lab/eng-support/claims-code-delta.md and specs/rp-168-claims-code-delta/**.
