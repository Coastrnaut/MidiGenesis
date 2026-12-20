# Quickstart: MG-2074

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0477d\.ac01_accent_metric_real_bar_grouping$|^core\.metrics_identity_w1$"
```

Expected: `research_metrics_check: OK (accent_grouping)` (strong eighths 1, 4, 7; v2 > 0.5; old value unchanged; 4/4
v2 == old), identity OK.
