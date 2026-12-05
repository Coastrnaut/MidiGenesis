# Status: RP-169 CLI scriptability

- State: done (research, doc-only; lead commits).
- Spec Kit: specify, clarify (3 self-answered), plan, checklist (requirements 16/16, study 22/22, 0 unticked; spec fixed for CHK005, CHK019 and SC-002), tasks (T001..T011), analyze (2 LOW, 0 critical), implement, converge (1 partial finding -> T012, done; re-check converged).
- Outputs: docs/lab/eng-support/cli-scriptability.md; docs/lab/eng-support/tools/rp169_probe.py, rp169_report.py; scratch out/eng-support/rp169/ (probe.json, matrix.json, cmd_owners.json).
- Result: 156 steps over 42 experiments; 99 CLI steps: 27 exist at the pin, 2 on main only, 70 missing; 57 runner-side. Studio form: 0 (no `studio` verb at pin or main). 8 capabilities missing with no R6 feature naming a command (U1..U7).
- Probe: 47 offline commands on build f30c9b8d; re-run exit codes identical; generate and mgl compile repeats byte-identical; stale-base change.commit exits 7.
- Offline: no provider flag, no network, no credential file read; no product file changed. Concurrent uncommitted edits to docs/lab/round6/* in this worktree are not from RP-169.
