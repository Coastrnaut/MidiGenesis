# Quickstart: MG-374 Critique revision loop

```powershell
cmake --build --preset windows-msvc-release -j 16 --target durable_critique_core_check
ctest --preset windows-msvc-release -R "durable_critique" -j 16
cmake --build --preset windows-msvc-core-debug -j 16 --target durable_critique_core_check
ctest --preset windows-msvc-core-debug -R "durable_critique" -j 16
```

Expected `durable_critique_check: OK`: records per round and stop; resume equals uninterrupted; no duplicate
candidates; citations verified and a fabricated one refused; tool turns charged; basis on every record; main unchanged.
