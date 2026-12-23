# Quickstart: MG-3452

```text
set QT_QPA_PLATFORM=offscreen
ctest --preset agent-ninja-release -R "^test_real_validation_connect$" --timeout 900
```

Expected: the slot `connectUsesKeyRing` passes (exit 0, Claude block connected, key label `k1`, the mock key text found
in no file of the output or key-ring folder, ledger keys unchanged, `--key-file` beside `--share` exits 2); the existing connect tests still pass.

Real use (operator, paid client, no spend): `mg_real_run connect --share research --local no --out DIR`.
