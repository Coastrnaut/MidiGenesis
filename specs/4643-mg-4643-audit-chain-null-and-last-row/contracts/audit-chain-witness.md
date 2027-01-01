# Contract: `midigenesis_ws validate`, audit chain with build records (MG-4643)

Extends `specs/1718-mg-1718-mgl-plan-and-diagnostics-operator-measure/contracts/audit-chain.md`; the hash forms, the other
reasons and the JSON shape stay as they are there.

| Song | Exit | Text line | JSON `auditChain` |
|------|------|-----------|-------------------|
| a row with a build record has no chain value | 5 | `audit chain: broken at row 1 (chain_missing)` | `status` broken, `brokenAt` 1, `reason` chain_missing |
| a build record names a row that is not there | 5 | `audit chain: broken at row 3 (row_missing)` | `status` broken, `brokenAt` 3, `reason` row_missing |
| two build records name one row | 5 | `audit chain: broken at row 3 (row_missing)` | the same |
| rows without chain values and build records | 0 | `audit chain: unchecked, 3 rows from an older version` (one: `1 row`) | `status` unchecked, `chained` 0, `unchained` 3 |
| no rows and no build records | 0 | `audit chain: empty` | `status` empty |

- A broken chain adds the problem line `audit_chain_broken: provider audit row N: <reason>`. The lowest number is reported.
- A build record that can't be read stays the problem `audit_build_damaged` and is no witness. When they can't be read at all,
  their error is the problem. In both cases the exit code is 5 and the chain values are still checked: a fault found there is
  reported as broken; without one the `status` is `incomplete` and the text line is `audit chain: not fully checked, because the
  build records of AI exchanges can't all be read`.
- Row numbers need not start at 1 or be without gaps.
- The check writes nothing.

**What it can't show.** The chain has no secret key. It shows careless edits, not a forger: someone who changes a row,
recomputes every value after it and edits the build records as well isn't seen. A song from between MG-1718 and MG-2609 has
no build records; there, emptied chain values read as `unchecked`, and a removed last row isn't seen.
