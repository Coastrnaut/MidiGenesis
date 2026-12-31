# Quickstart: MG-5365

Build only the two checkers, then run the three tests (build and test tokens as in CLAUDE.md):

```text
cmake --build --preset agent-ninja-release --target mg_oracle_ne5 mg_oracle_smf
ctest --preset agent-ninja-release -R "^ne5\."
```

Expected: `ne5.role_results` prints one line per folder and `ne5 role results: 29/29 folders`; `ne5.lineage_receipts` prints `54/54 rows, swap file 2 mismatches, 3/3 version
refusals`; `ne5.link_check` and `ne5.independent_multiset` pass.

One folder by hand: `mg_oracle_ne5 freeze …`, then `mg_oracle_ne5 q10 … --case <folder> --out <new folder>` (specs/1149-…/contracts/ne5-q10-cli.md). Never on a real folder before ruling 385
is lifted.
