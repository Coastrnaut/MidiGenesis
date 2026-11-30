# Quickstart: validate MG-249

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_transition_generation|test_catalog|cli.catalog|baseline" --output-on-failure
```

Expected: window, pivot, thinning and ramp arithmetic by hand; for every strategy the exact split at the window
start, the body rule, the window rule and the boundary over 5 seeds x 5 contexts x window_bars {1, 2} with >= 2
distinct outputs; each property fails for the other strategies and the six named existing ones; typed errors;
catalog +7; baseline unchanged. Logs in `.autonomy/evidence/MG-249/`. See
[contracts/transition-generation-api.md](contracts/transition-generation-api.md) and [data-model.md](data-model.md).
