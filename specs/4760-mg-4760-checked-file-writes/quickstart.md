# Quickstart: MG-4760

Targets: `mg_core_tests`, `midigenesis`, `midigenesis_studio_core`.

```text
ctest --preset agent-ninja-release -R "^(core.checked_writes|cli.audibility|cli.seam_preview|core.factory_picks|cli.factory_pick|cli.r6_studio_metric_card)$"
```

Expected: all pass; `core.checked_writes` prints `checked_writes_check: OK`. The situations are in [contracts/checked-writes.md](contracts/checked-writes.md).
