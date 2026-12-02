# MG-582 evidence (agent run, 2026-12-01)

Source: implementation commit `ff92bd98` on top of `04ae2f5c` (Round 4 plan commit). Tooling feature: Python checkers
and the governance/docs CTest selection only; no C++ change, no native build in this worktree (owner speed rules).

| File | What it shows |
|---|---|
| `preflight.txt` | HEAD, ledger counts, binding from the plan entry (MG-582 not yet in the ledger) |
| `analyze.txt` | speckit-analyze findings and the remediated HIGH item |
| `red-phase.log` | the new suites failing before implementation (34 run: 5 failures, 26 errors; audit module missing) |
| `extend-simulation.log` | `ledger.py extend --round 4` on a temporary copy: dry run, extend (581 -> 610, 581 of 581 prior records canonically unchanged, 29 pending), second run refused, validator, Round 3 and Round 4 audits OK on the copy |
| `configure.log` | worktree configure (needed to register the three new CTest tests) |
| `ctest-governance-docs.log` | `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 6` on the clean tree |
| `docs-check-main-binaries.log` | `docs_check.py` run with the main checkout's prebuilt executables (see limitations) |

Limitations:
- Five selected tests launch built executables (`governance.workspace_fault_oracle`, `governance.workspace_sqlite_oracle`,
  `governance.workspace_envelope_oracle`, `docs.check`, `docs.check_negative`); this worktree has no native build, so
  they fail with "tool not found" here. They do not read any file this feature changed except `README.md` (docs.check).
  `docs_check.py` run with the main checkout's older prebuilt executables reports 9 defects, all from that stale build
  or its missing Qt runtime PATH (MCP tool count 69 vs 70, sample hashes, `midigenesis_ws` exit 0xC0000135); none is in
  the README lines or links this feature changed (1544 links verified, 0 link defects). The lead gate covers them.
- The repository ledger was not written; the extend was exercised on temporary copies only.
- User-profile path prefixes in these logs are replaced by `%USERPROFILE%`.
