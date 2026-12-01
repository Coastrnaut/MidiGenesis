# Quickstart: MG-457 Candidate generation UI

Prerequisites: configured `windows-msvc` and `windows-msvc-core` presets (see CLAUDE.md "Build").

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.variant_jobs|test_variant_generation_panel" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.variant_jobs"
```

Expected:
- `variant_jobs_check: OK` with scenarios: request before work, seeds base + i, refusals (count, seed, tracks, locked,
  agent, final task, paused session, read-only), stored/same-as/refused rows, cumulative request and token limits with
  unknown tokens, cancel, interrupted rows (native rerun, provider acknowledgement), reload without generator calls,
  main head unchanged.
- `test_variant_generation_panel` passes: offscreen panel over a SQLite project file; Generate stores a job and
  candidates; limits text before and after; reopen in a new store instance lists the same rows and makes no generator
  call; Continue runs only missing variants; read-only disables generation with the reason; tab chain and accessible
  names.
