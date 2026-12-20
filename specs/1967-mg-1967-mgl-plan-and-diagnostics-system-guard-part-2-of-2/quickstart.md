# Quickstart: MG-1967

```
ctest --preset agent-ninja-release -R "^mgl\.section_overrides$"
```

Expected: pass. It fails when a muted, not-entered or energy-rested cell has a note starting in it, or when a density
override does not thin.
