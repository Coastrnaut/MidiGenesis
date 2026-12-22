# Quickstart: MG-1360

Build (agents: Release, through the build token) then:

```
ctest --preset agent-ninja-release -R "^(backlog\.cap_0074\..*|core\.bench_cell_turn_diagnostics|core\.bench_turns_full_diagnostics|governance\.interface_index)$"
```

Expected:
- `backlog.cap_0074.ac01_*`: the planted empty arrangement is not complete; pairs join by brief and seed; mismatched
  reports are refused; split is "not_reported" without a breakdown.
- `backlog.cap_0074.ac02_*`: the four fixtures give none / reasoning / output / unknown; the healthy short answer is none.
- The existing bench tests pass unchanged (old reports rewrite byte for byte).

No real model is contacted. A real comparison run (`real_validation bench --provider local --reasoning ...`) is a
research or owner decision and is not part of the checks.
