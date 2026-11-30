# Quickstart: MG-264

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: kick-bass 0.75; coverage 5/12; collisions 1/9; accent agreement 1.0 and (1 - 2 x 0.9622504)/3;
timing 10.4167 ms at 120 BPM, 20.8333 ms at 60 BPM; genre interpretation differs (house vs hiphop);
unknowns; oracle 0 mismatches; 79 metrics. Declare a genre: composition metadata `analysis.style` = `house`.
