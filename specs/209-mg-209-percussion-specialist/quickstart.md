# Quickstart: MG-209 Percussion specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_percussion orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_percussion|core.orchestration_standalone"
```

Expected:

- On hand-built scores, each of these is reported in its bar:
  - channel 1
  - key 30
  - a 7-tick offset
  - a double snare
  - three hands at once
  - closed and open hi-hat together

  A clean groove has no findings.
- Synthwave and drum and bass each rank their own profile's drum strategy first, and the two differ. Techno's strategy is tried first and dropped as unplayable, with the reason (open and closed hi-hat together).
- Every candidate is playable on channel 10 with GM keys, stays inside the requested hits-per-bar range, and has a
  fill when one is requested.
- An impossible range returns `orch.perc.infeasible`.
- Locked hits survive.
- A locked drum track or section returns `orch.perc.locked`.
- An approved proposal equals its dry run.
- Mock commentary is labelled as not a real model.

Contract: [contracts/percussion-api.md](contracts/percussion-api.md).
