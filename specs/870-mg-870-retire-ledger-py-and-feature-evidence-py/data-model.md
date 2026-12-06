# Data Model: MG-870

## Case (`tests/ledger_cpp/cases/<set>/<NN-name>.cmake`)

| Field | Meaning |
|---|---|
| `doc` | ledger text of the pinned commit; the case edits it (`string(JSON ... SET)`) |
| `CASE_ARGS` | mg_ledger arguments (default: the run's `-DCOMMAND`); `@SIDE@` = the case output folder |
| `CASE_ENV` | extra `NAME=value` environment |
| `EXPECT`, `EXPECT_EXIT`, `EXPECT_EMPTY_STDOUT` | required text in raw stdout, exit code (default 1), empty stdout |
| `COMPARE_FILES` | output files fingerprinted by sha256 |
| `CASE_WRITES`, `EXPECT_UNCHANGED` | the command may write the ledger / must leave it unchanged |
| `CASE_STDOUT_DROP` | regex of line starts replaced by `<line dropped>` |

Rule: case names are unique within a set; a case belongs to exactly one set; a legacy test may run cases of several
sets.

## Fixture (`tests/ledger_cpp/expected/<set>/<NN-name>.txt`)

```text
exit <code>
ledger unchanged | ledger changed: <n> diff lines, sha256 <hex>
file <name> sha256 <hex>        (0..n lines, COMPARE_FILES order)
--- stdout
<normalized stdout>
```

Normalization: CRLF to LF; `@SIDE@`, `@CASE@`, `@REPO@`, `@HEAD@` placeholders; the local-evidence info line dropped.
Lifecycle: written only with `RECORD=ON`; a change is reviewed in the diff and listed in `parity.md`.

## Parity record (`specs/.../parity.md`)

Pinned commit; per set the number of cases, SAME count, differences and resolution; the coverage map (deleted Python
test method -> case or reason); run times (before/after); log sha256 values of the local evidence.
