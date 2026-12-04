# RP-166 status: gate-time and CI profile

- **State**: implemented, awaiting the lead's commit (the agent does not commit).
- **Date**: 2026-12-03 (input cut-off: manifest MG-638/20261204T002805Z, CI run 47243380729).
- **Spec Kit**: specify, clarify (3 self-answered), plan, checklist, tasks, analyze (0 critical/high), implement,
  converge (1 finding, T016, done) all run.
- **Checklists**: requirements.md 16/16, profile-quality.md 22/22; 0 unticked items.
- **Tasks**: T001-T016 all [X].
- **Outputs**:
  - docs/lab/eng-support/gate-time-profile.md (report, 7 ranked proposals, Appendix A regenerated tables)
  - docs/lab/eng-support/tools/rp166_gate_profile.py (stdlib, `python -I`, read-only)
- **Checks**: rerun on the same inputs is identical apart from one intended wording change (SC-004). The shared
  checkout is untouched by this feature: its `git status` shows only engineering's own CLAUDE.md edit and the MG-638
  evidence folder (SC-005). No forbidden words or attribution lines. The governance/docs ctest was not run because
  the research worktree has no build tree; the lead gate runs it.
- **Headline numbers**: R4/5 median gate 17.2 min; test-release 884 s latest (58%); governance/docs/policy Python
  checks 67% of serial test time and 3-7x slower since MG-610; RUN_SERIAL 540 s, which sets 61% of test-release
  wall time; CI 92/100 cancelled (queued, 0 runner minutes), 50.3 h red streak, Debug PDB/ilk disk failures in 4 runs.
- **Next**: engineering decides whether to adopt P1-P7 (backlog; no MG ids created by research).
