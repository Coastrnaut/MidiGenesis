# Quickstart: validate MG-873

From the slot root (agent wrapper per CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release`.
2. Targeted tests:
   `ctest --preset agent-ninja-release -R "^(governance\.r6_no_python_tooling|governance\.r6_no_python_tooling_selftest|governance\.round6_bootstrap|governance\.round6_migration|governance\.r6_merge_order|governance\.r6_premerge_freshness|governance\.r6_spec_frozen_at_gate|governance\.baseline_negative|governance\.baseline_integrity|governance\.baseline_report|governance\.r6_ledger_cpp_.*)$"`
   Expected: all pass.
3. `git ls-files scripts` → `scripts/README.md` and `scripts/experiments/**` only.
4. Test list: `ctest --preset agent-ninja-release -N` compared with the base commit's list → no name removed.
5. Perturbation: change one byte of `tests/ledger_cpp/expected/bind/ledger_hit.txt` and of one premerge fixture, run the
   driver, expect failure naming the case; restore.
6. Full suite: `ctest --preset agent-ninja-release --timeout 900 -E governance.r6_holdout_sealed`.
