# Quickstart: validate MG-240

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_graph_composition|test_catalog|cli.catalog|governance.research_register" --output-on-failure
```

Expected: graph operations agree with their oracles; disconnected, odd-degree, directed and out-of-range inputs fail
with the typed errors; generic rules and each strategy property hold over 5 x 5 seeds x 5 contexts; each property
fails for the other strategies and the six named existing ones; typed strategy errors; `242 strategies`; baseline
unchanged; the register validates with S101-S105. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-240/`. See [contracts/graph-composition-api.md](contracts/graph-composition-api.md) and
[data-model.md](data-model.md).
