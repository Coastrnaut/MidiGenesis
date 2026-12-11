# Quickstart: MG-1150 validation

Prerequisites: MG-1079 FR-002 (amendment 003), MG-1127 mock adapter and spy, MG-1134 cell records and MG-1027
`runBounded` implemented; not inside a quiet window (E06, E13, E29, E41, E46, E49), which is active while
`.claude/worktrees/build-tokens/quiet-window` exists in the main checkout. Never point any option at the
frozen bin-root, the freeze worktree, reserve-build binaries or MidiGenesis-out run folders.

1. Build (agent slot, through the build token): `cmake --build --preset agent-ninja-release` (wrapped as in CLAUDE.md).
2. Run the feature tests: `ctest --preset agent-ninja-release -L ne6 -j 8 --timeout 900` (wrapped through the test
   token). Expected: the six tests of [contracts/ne6-cli.md](contracts/ne6-cli.md) pass.
3. Manual dry run on a synthetic order (temporary folder):
   `mg_evidence ne6 check-order --order synth.order --sealed-sha256 <hash>` prints the pairs in file order; changing
   one byte prints `error ne6.sealed_order_changed: sealed order changed` and exits 7.
4. Targeted regressions (cycle-time rule 2): the MG-1079 journal tests (`core.budget_journal_faults`), the fullsong mock
   tests, `^(governance|docs)\.` and the evidence suite (`-L evidence`).

Expected evidence: ctest logs with exit codes, spy count 0 in every cell log, no file written outside the temporary
folders.
