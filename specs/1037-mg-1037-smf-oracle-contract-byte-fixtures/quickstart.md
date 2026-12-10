# Quickstart: MG-1037

From the slot root, through the token wrappers (r8-agent-common.md):

1. Build: `cmake --build --preset agent-ninja-release --target mg_oracle_smf -j 8`.
2. Contract: `ctest --preset agent-ninja-release -R "^oracle\.smf_contract$" --timeout 900`; expect
   `smf contract: N/N cases, P/P planted rejected, ... 0 bad offsets`.
3. Parity unchanged: `ctest ... -R "^governance\.(r6_oracle_smf_parity|oracle_independence)$"`; expect 23/23 and
   `real list clean, 3/3 planted cases detected`.
4. Manual: `mg_oracle_smf --tuples tests/oracles/fileformat/contract/mid/g14_plain.mid` prints the three G14 tuples.

## Results (2026-12-09, slot-2, agent-ninja-release)

- `oracle.smf_contract`: pass (35 fixtures pinned, 38/38 cases, 10/10 planted rejected, 1664 mutation inputs, 0 bad
  offsets). Judged by its exit code (no pass pattern), so `governance.r6_test_honesty` needs no reason entry.
- `governance.r6_oracle_smf_parity` 23/23, `governance.oracle_independence`, `governance.r6_pin_manifest` (after the
  pins regeneration with class input for `contract/manifest.sha256` and `contract/README.md`), `governance.r6_test_honesty`:
  pass.
- `^(oracle|governance|docs)\.` (396 tests): all pass except `governance.r6_evidence_build_record` (EBR-007: commits
  d37e32b22d51 and a8a21ffcce1d change build inputs after the freeze; branch-wide Round 8 state, not this feature's
  files).

## Converge (2026-12-09)

Converged: FR-001..FR-018, US1..US3 acceptance scenarios and the plan touch-points are met by the committed code and
fixtures; no convergence tasks appended.
