# Quickstart: MG-3720

```sh
cmake --build --preset agent-ninja-release --target mg_evidence mg_evidence_poll mg_evidence_fidelity_test midigenesis
ctest --preset agent-ninja-release -R "^(evidence\.fidelity_(compare|members|run)|cli\.chart_import)$"
```

Expected: all pass. `evidence.fidelity_run` covers dialects on both stages, set B with and without `--set-b-dialect`,
`%` and apostrophe paths, probe faults, a timeout row, an input sha mismatch and `--members members.json`.
