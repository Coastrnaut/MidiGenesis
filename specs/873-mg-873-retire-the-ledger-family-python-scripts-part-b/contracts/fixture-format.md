# Contract: converted drivers

## Invocation

```text
cmake -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DRECORD=ON] -P tests/ledger_cpp/bind_diff.cmake [-DPYTHON=<spec kit interpreter>]
cmake -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DRECORD=ON] -P tests/r6/process/{premerge_freshness,merge_order,spec_frozen}.cmake
cmake -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> -P tests/ledger_cpp/baseline_negative.cmake
```

- Default: compare each fixture case with its file (data-model.md); any difference fails the driver, the message names
  the case and shows both texts. A missing fixture file fails the case.
- `-DRECORD=ON`: write the fixtures and pass the comparison (the only way to update them).
- Final lines unchanged: `bind_diff.cmake: all cases ok`, `<driver>: all cases passed`, `baseline_negative.cmake: all
  cases ok` (CTest PASS_REGULAR_EXPRESSION values unchanged).
- `-DPYTHON=` on the premerge and baseline drivers: ignored.

## Guard (`mg_repo_check no-python-tooling`)

- No `PENDING MG-873` line; summary `no python tooling: OK (<t> files, <a> allowed, <p> pending)`.
- A guarded doc naming one of the four scripts: `DEFECT <doc>:<line> [deleted-script-in-docs] names deleted script <name>`.
