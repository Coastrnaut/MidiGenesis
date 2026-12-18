# Quickstart: MG-3452

```text
set QT_QPA_PLATFORM=offscreen
ctest --preset agent-ninja-release -R "real_validation_connect" --timeout 900
```

Expected: `mg_3452.connect_uses_key_ring` passes (exit 0, Claude block connected, key label `k1`, the mock key text found
in no output file and not in stdout); the existing connect tests still pass.

Real use (operator, paid client, no spend): `mg_real_run connect --share research --local no --out DIR`.
