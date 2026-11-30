# Quickstart: MG-272

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_localization|test_metric_|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: planted cluster -> bar 5 first flagged with all cluster note ids, Keys track flagged; composition JSON
and all song-level values unchanged; suggestions advisory; unknown id, audio id and bad options refused;
oracle 0 mismatches; every existing metric test unchanged. See [data-model.md](data-model.md).
