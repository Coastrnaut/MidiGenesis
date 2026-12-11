# Quickstart: MG-1148 NE5' a

Validation guide for the implementer and the oracle-independence reviewer. Agents build and test through the build
and test tokens at below-normal priority (CLAUDE.md slot rules); never during a quiet window; never on study data.

## Prerequisites

- A configured Release build of the branch (`agent-ninja-release` in a slot, or `windows-msvc` for the record).
- Inputs are repository fixtures only: `tests/oracles/ne5/contract/` and the corrupt files in
  `tests/oracles/fileformat/planted/`.

## Scenarios

1. **Configure-time independence (US1 AS1)**: configuring the build succeeds and prints no
   `ne5 independence:` error; `build/.../oracles/oracles.targets` holds a `target=mg_oracle_ne5` block with no `mg_*`
   link and no product include directory.
2. **Planted variants (US1 AS2, SC-001)**: `ctest -R "^ne5\.link_check$"` passes: the clean planted project
   configures, the `link_core` and `include_product` projects fail naming `mg_core` and the include folder.
   `ctest -R "^governance\.oracle_independence$"` passes with `8/8 planted cases detected`.
3. **Identity (US1 AS3)**: `mg_oracle_ne5 --identity` prints three hex lines; two calls print the same lines.
4. **Multiset and planted songs (US2, SC-002, SC-003, SC-004)**: `ctest -R "^ne5\.independent_multiset$"` passes:
   every hand fixture's TSV equals its expected file after the header line, its header hash equals `--identity`,
   repeat runs are byte-equal, and the missing-window, empty-track and corrupt-file cases fail with their codes.
5. **No regression (SC-005)**: `ctest -R "^(oracle\.smf_contract|governance\.r6_oracle_smf_parity|oracle\.lock_contract)$"`
   and `ctest -R "^(governance|docs)\."` pass unchanged.

Full contracts: [contracts/ne5-cli.md](contracts/ne5-cli.md), [contracts/ne5-reports.md](contracts/ne5-reports.md);
fields and failure codes: [data-model.md](data-model.md).
