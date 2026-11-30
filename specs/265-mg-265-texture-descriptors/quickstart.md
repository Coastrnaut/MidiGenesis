# Quickstart: MG-265

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_metric_texture|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: empty fixture all seven unknown; monophonic line polyphony 1 / variance 0 / register 1 / sustained 0
/ empty beats 0; polyphonic fixture 3.4 / 1.44 / 1.8 / 0.6, empty beats 4/9, active-track variance 8/9,
density arc -0.6099942813304187; block chords sustained 0 with polyphony 3; arch vs valley order (same bars) opposite
sign; style interpretation differs between styles for the same value; oracle 0 mismatches; 86 metrics.
See [data-model.md](data-model.md) and [contracts/texture-metrics-api.md](contracts/texture-metrics-api.md).
