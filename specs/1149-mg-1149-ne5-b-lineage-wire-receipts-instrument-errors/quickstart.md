# Quickstart: MG-1149 NE5' b

Validation guide for the fixture run. Fixtures only: never run NE5' on study core or extension cells before their last
end record (Q sealing), never during a quiet window (while
`.claude/worktrees/build-tokens/quiet-window` exists in the main checkout), and never name the frozen bin-root, the freeze worktree, the
reserve-build binaries, `MidiGenesis-out` or `out/r6-holdout` as an input or output.

## Prerequisites

- MG-1148 merged (endpoint target, identity hash, multiset) and MG-1149 implemented.
- A configured Release build (agent slot: `agent-ninja-release`; gate: `windows-msvc-release`).

## Run the feature test

```powershell
ctest --preset windows-msvc-release -R "^ne5\.lineage_receipts$" --output-on-failure
```

Expected: one test, PASS. Its log shows, in order:

1. Input copies verified: q10-rule-v2.md sha256 `01ad3410…09cdf3`, q10-cases-v2.md sha256 `fdf8cb3a…107263`.
2. Fixture manifest verified; every `song.mid` re-derived from its hex listing.
3. `freeze` writes a record into the test folder; a second `freeze` to the same path is refused `ne5.freeze.exists`.
4. 45 song cases and 9 set files run; `check` prints `ne5 check PASS 54/54`.
5. `check` against `planted/expected-x02-swap.tsv` exits 5 with exactly 2 mismatches (R7-6d, R7-3a).
6. Planted version cases: a one-byte-appended endpoint copy → `ne5.version.changed_binary`; a one-byte-changed rule copy
   → `ne5.version.changed_rule`; a one-byte-changed case copy → `ne5.version.changed_cases` (3 of 3).
7. A path containing `MidiGenesis-out` → `ne5.path.forbidden`; an existing output folder → `ne5.out.exists`.

## Related checks

```powershell
ctest --preset windows-msvc-release -R "^(ne5\.|governance\.oracle_independence$|oracle\.smf_contract$)"
```

MG-1148's `ne5.independent_multiset` and the oracle independence check pass unchanged (SC-005).

## Contracts

CLI: contracts/ne5-q10-cli.md · inputs: contracts/q10-input-records.md · expectations: contracts/q10-expectation-file.md
· reports and frozen record: contracts/q10-reports.md.
