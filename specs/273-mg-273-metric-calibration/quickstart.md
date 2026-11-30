# Quickstart: MG-273

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_calibration|oracle.metric_calibration|core.metric|test_metric_" --output-on-failure
build\windows-msvc\tests\Debug\metric_tool.exe calibrate
```

Expected: every (style, symbolic metric) has a band or "insufficient"; confidences in 0..1 and below 1; bands
unchanged when a held-out piece changes; held-out coverage reported; the maximum vector fits worse than the
median vector; transposition sweep leaves pitch-class metrics invariant; oracle "0 mismatches"; baseline and
registry unchanged. See [data-model.md](data-model.md) and [contracts/calibration-api.md](contracts/calibration-api.md).
