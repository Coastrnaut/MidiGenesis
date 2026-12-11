# Data model: retained-invariant map (MG-1016)

`tests/evidence/entries/minv/invariants.tsv`, UTF-8, tab-separated, header exactly:
`entry invariant kind test assertion successor notes`

| Column | Rule |
|---|---|
| entry | a crosswalk id (MG-1015 `entries.tsv`) |
| invariant | non-empty one line |
| kind | `native-new`, `retained`, `harness`, `pending` |
| test | registered CTest name; `-` only for `pending` |
| assertion | assertion id inside the test or `-` |
| successor | non-empty: who owns or ports the invariant |
| notes | text or `-` |

Rules: no tab, `;`, `[` or `]` in a field. `native-new` tests are one of `evidence.r8_inv_step_loops`,
`evidence.r8_inv_pair_fields`, `evidence.r8_inv_by_construction`. `retained` tests do not match `^research\.r6_` or
`^research\.r7_equiv_`. `harness` tests match `^research\.r6_`. Coverage: every crosswalk row with disposition
`invariant-tests` plus E29 and E31 has at least one row. "Not yet retirable" = entries with a `harness` or `pending`
row.
