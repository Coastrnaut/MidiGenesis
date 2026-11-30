# Quickstart: validate MG-241

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_stochastic_phrases|test_catalog|cli.catalog|governance.research_register" --output-on-failure
```

Expected: feasibility matches the hand example and exhaustive enumeration; impossible constraints fail with
`stochastic.infeasible`; grammar strings are in the language with frequencies within 0.02 of their exact
probabilities; declared weights and persistence are matched; each strategy property holds over 5 x 5 seeds x 5
contexts and fails for the other strategies and the six named existing ones; typed errors; `247 strategies`; baseline
unchanged; the register validates with S106-S109. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-241/`. See [contracts/stochastic-phrases-api.md](contracts/stochastic-phrases-api.md) and
[data-model.md](data-model.md).
