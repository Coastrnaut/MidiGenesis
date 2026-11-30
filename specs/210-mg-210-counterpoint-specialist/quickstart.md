# Quickstart: MG-210 Counterpoint specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_counterpoint orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_counterpoint|core.orchestration_standalone"
```

Expected:

- Hand-built two-track scores report, each in its bar: a crossing, parallel fifths, parallel octaves, an
  unprepared strong-beat dissonance, a leaping weak-beat dissonance, too wide spacing, a long similar-motion run,
  and a dissonance share over the ceiling. A correct passage has no findings.
- With `allowCrossings` the crossing is informational and marked allowed.
- A prepared suspension (held note, resolving down by step) is accepted under `species`.
- Every candidate, rechecked by the test oracle, has zero crossings, zero parallel perfects and a dissonance share
  within the ceiling; a lower ceiling never admits a higher share; an impossible style returns `orch.cp.infeasible`.
- Locked notes survive; a locked track or section returns `orch.cp.locked`; an approved proposal equals its dry run.
- Mock commentary is labelled as not a real model.

Contract: [contracts/counterpoint-api.md](contracts/counterpoint-api.md).
