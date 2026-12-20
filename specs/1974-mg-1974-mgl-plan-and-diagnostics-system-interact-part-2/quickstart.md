# Quickstart: MG-1974

```
ctest --preset agent-ninja-release -R "^(ai\.long_plan_outline|core\.prompt_kit)$"
```

Expected: pass; fails if the long brief yields a truncated plan in outline mode.
