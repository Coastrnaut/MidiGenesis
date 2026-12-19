# Quickstart: MG-1296

Build `mg_core_tests` (agent-ninja-release), then:

```
ctest --preset agent-ninja-release -R "backlog\.cap_0010\." --timeout 900
```

Expected: three tests pass; the output prints one line per scene (song160, notes100k, notes1m) with cold, p50, p95,
max, frames and "33 ms: met|missed", 0 mismatches, and the plant lines (density hits and LOD grid fail on mismatches;
deferred plant p95 >= 40 ms, missed).
