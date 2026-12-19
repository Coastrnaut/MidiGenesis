# Quickstart: MG-1420

```text
ctest --preset agent-ninja-release -R "^(core\.analysis\.boundary_cadence_labels|gui\.punch_join\.boundary_leap|gui\.boundary_cadence\.select_jumps)$" --timeout 900
```

Expected: all pass (offscreen). The core test prints `boundary_cadence_check: OK` and checks fewer unknowns than the
seam cadence on its five-song set.
