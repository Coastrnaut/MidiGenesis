# Quickstart: MG-551 Performance gate

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16
powershell -NoProfile -File scripts\run-performance-gate.ps1          # full run (tens of minutes)
python -I scripts\performance_gate.py check .autonomy\evidence\MG-551\<run>\gate.json
ctest --preset windows-msvc-release -j 16 -R "perf\.performance_gate|^(governance|docs)\."
```

Expected: gate.md lists every manifest metric with value, baseline, regression, target result "on this host", the host
and load, and the blockers.
