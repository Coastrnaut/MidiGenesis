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

## Re-verification after decision 212 (2026-12-18, slot-4, feat/mg-1037-1038)

Base: proto/1217 3f62ca326, plus a one-line local build fix to factory_batch_cli.cpp; proto supersedes that fix.
`/speckit-converge` found no gaps, and tasks.md is unchanged.

Results:
- `oracle.smf_contract` passes: 35 fixtures pinned, 38/38 cases, 10/10 planted rejected, 26 mutation runs (1664
  inputs, 0 bad offsets).
- `governance.oracle_independence` and `governance.r6_oracle_smf_parity` pass.
- The SMF, midi_export and golden run passed 40 of 40.

Plan predecessors MG-1018 and MG-1023 are still pending. The divergence note in spec.md (Assumptions) applies: the
oracle may not use product code, so this feature needs none of theirs. A pass record therefore needs that divergence
note in the ledger (`mg_ledger validate`: pass with a predecessor that has not passed).

Ledger acceptance clauses RR12-0026 and RR16-0017 moved to MG-3489 and MG-1094 (ledger notes, 2026-12-12). They are not
claimed here.
