# Quickstart: MG-1368

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0082\.|^backlog\.cap_0044\.ac01_cache_setting$|^core\.final_turn$" -j 8
```

Expected: 3 bodies each with 3 markers and none on appended turns; audit records with `cache` only when caching is on;
MG-1330's body test still passes.
