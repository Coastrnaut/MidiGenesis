# Quickstart: validate MG-239

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_reaction_automata|test_catalog|cli.catalog|governance.research_register" --output-on-failure
```

Expected: every model matches its hand-written reference steps and independent implementation; generic rules and each
mapping property hold over 5 x 5 seeds x 5 contexts; each property fails for the other strategies and the six named
existing ones; typed errors; `237 strategies`; baseline unchanged; the register validates with S095-S100. Then the full
Debug, Release and core presets with logs in `.autonomy/evidence/MG-239/`. See
[contracts/reaction-automata-api.md](contracts/reaction-automata-api.md) and [data-model.md](data-model.md).
