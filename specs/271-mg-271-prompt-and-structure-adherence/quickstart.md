# Quickstart: MG-271

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_structure_adherence|core.metric|oracle.metric_families|benchmark.round1|governance.protocol" --output-on-failure
```

Expected: every planted violation reported once with its exact section, bars, ticks, track and note ids and
its hard/soft category; satisfied piece score 1; composed piece 0 hard violations against its own compose
request; invalid requests refused (`adherence.bad_request`); oracle 0 mismatches; protocol check clean.
See [data-model.md](data-model.md).
