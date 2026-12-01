# Quickstart: MG-513

```powershell
python -I tests/oracles/tempo_map_oracle.py tests/fixtures/tempo_map/reference_v1.json   # "tempo_map_oracle: OK cases=N probes=M"
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "tempo|transport|oracle.tempo_map|test_core_model|test_export"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.tempo_position
```

Expected results: every probe matches in the oracle and in the C++ tests, the render onset error is at most 1 sample, and the existing core-model and export tests pass unchanged.
