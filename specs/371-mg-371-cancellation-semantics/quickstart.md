# Quickstart: MG-371 Cancellation semantics

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "cancellation" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "cancellation" -j 16
```

Expected: mid-stream cancel stops at the next event and records response-incomplete; a 10 s wait ends promptly on
cancel; providers are cancelled once; completed work retained; in-flight requests listed and still pending decisions;
admission refused after cancel. `core.cancellation` prints `cancellation_check: OK`.
