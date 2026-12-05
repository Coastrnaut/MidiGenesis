# Status: RP-170 Golden and fixture churn study

- **State**: implemented (research, doc-only; awaiting lead commit)
- **Date**: 2026-12-03
- **Outputs**:
  - `docs/lab/eng-support/golden-churn.md` (report: top churners, totals, triggers, assertion kinds, time cost, 5 proposals with acceptance criteria, keep-exact list, limitations)
  - `docs/lab/eng-support/tools/rp170_golden_churn.py` (deterministic stdlib miner; `python -I`; JSON to gitignored `out/rp170/`)
  - `specs/rp-170-golden-churn/**` (spec, plan, research, data-model, contracts, quickstart, checklists, tasks, status)
- **Evidence**: run pinned to origin/main `df46054791f9765aa760c8e73476a0a656a199a2`; two runs byte-identical (FR-014); spot check
  `git log --full-history --no-merges --diff-filter=M` gives 33 for the legacy MCP golden, 3 for corpus.json and 2 for
  compile/oracle.json, which matches the script (SC-002).
- **Checklists**: requirements.md 16/16, measurement.md 22/22; 0 unticked.
- **Spec Kit**: specify, clarify (3 answered defaults), plan, checklist, tasks, analyze (2 LOW findings, both handled),
  implement, converge (1 LOW partial: T013 contract alignment, done; rerun converged).
- **Boundaries**: no product code, tests, CMake or scripts changed; no network or provider calls; no MG ids.
