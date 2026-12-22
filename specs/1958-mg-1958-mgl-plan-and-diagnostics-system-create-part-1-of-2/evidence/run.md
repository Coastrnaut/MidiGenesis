# MG-1958 evidence (slot 6, 2026-12-22)

- Build: `mg_core_tests midigenesis` Release (agent-ninja-release, -j 5, build token), first compile clean.
- Own test: `ctest -R "^ai\.loop_refused_limit_counts$"` passed (`loop_counts_check: OK (planted faults caught: 2 of 2)`).
- Counts: breaking_repair refused 2, limit stop 1; regressing_repair refused 0 with 2 not-better selections; per-brief
  sums; repeat_fail off by default, fires at 2, the max-iterations bound wins at 2; 1 and 65 refused with
  orch.auto.loop.options and 0 mock calls; tempo-break song with repeat_fail 3 stops after 3 iterations.
- Planted faults caught: a counter that counts not-better selections; repeat_fail on by default.
- Area run: `loop_refused_limit_counts|r6_auto|auto_cli` 23 of 23 passed.
- Catalogues regenerated with cmake/regen_generated.cmake (intended): command-catalog.md (auto run stop param
  repeat_fail, outcomes + repeat_fail, result counts) and cli-reference.md. Interface index 0 defects; test honesty OK.
- No provider call (mock scripts), no spend.
- Convergence T011: cli.auto_loop_counts (tests/cli/auto_loop_counts.cmake) passed: default stop patience with refused 2, limit_stop 0, repeat_fail null, brief = SHA-256 of breaking_repair.json; max_iterations 1 gives limit_stop 1; repeat_fail 2 recorded; repeat_fail 1 refused (orch.auto.loop.options, exit 5). Planted fault (counts removed) caught.
