# Contract: docs/lab/eng-support/python-check-profile.md

Sections, in order:

1. Scope and method (worktree revision, tools, contention note, regenerate command).
2. Summary table: check | MG-638 s | measured s (plain) | root cause | fix | saving s.
3. Per-cause findings: shared causes grouped, each with evidence numbers (opens, launches by kind, listings, top
   cumulative functions) and the source file under out/eng-support/rp172/.
4. governance.owner_scripts in CI: run ids, one short evidence line each, cause class.
5. Fixes with acceptance tests: fix, location (script and function), saving, acceptance (verdict + ceiling s).
6. Total expected saving (serial s and estimated test-release wall effect).
7. Limitations.

Every number names its source file. Fixes are backlog for engineering; research edits no product file.
