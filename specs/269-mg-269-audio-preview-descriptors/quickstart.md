# Quickstart: MG-269

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_metric_audio|test_metric_pitch|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: analytic sine RMS -9.031 / peak -6.021 / crest 3.010 dB, centroid within 2% of 1000 Hz; half
silence 0.5 (+/- one window); full-scale square clipping 1, crest 0; clicks 4 per second; triangle vs saw
program: centroid differs, all non-audio values identical; empty composition: silence 1, RMS/crest/
transients/centroid unknown; oracle 0 mismatches; 110 metrics. See [data-model.md](data-model.md).
