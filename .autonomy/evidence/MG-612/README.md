# MG-612 evidence (Round 5 tooling bootstrap)

- `preflight.txt`: HEAD, ledger counts (611: 609 pass, 2 blocked), autocreator.md blob at 9c033419 and HEAD.
- `baseline-ctest.log`: governance/docs suite before any change; 5 failures because the warm slot has no built
  binaries (docs.check, docs.check_negative, workspace_{fault,sqlite,envelope}_oracle: "tool not found").
- `red-phase.log`: the new suites before implementation (extend round 5 unsupported, round5 audit module missing).
- `analyze.txt`: speckit-analyze findings (0 critical; 2 high covered by the plan).
- `configure.log`: `cmake --preset windows-msvc` after registering the three new tests (and after merging MG-613).
- `extend-simulation.log`: `ledger.py extend --round 5` on a copy of the live ledger: 611 -> 643, 611 of 611 prior
  records canonically identical, 32 pending, second run refused; validate, round3/round4/round5 audits OK on the copy.
  The repository ledger was never written.
- `ctest-governance-docs.log`: `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16`: 98/103 pass;
  the 5 failures are the same binary-dependent tests as in the baseline (environment, not this change).
