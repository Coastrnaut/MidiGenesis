# Quickstart: MG-212 Expression specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_expression orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_expression|core.orchestration_standalone"
```

Expected:

- The review reports, each in its bar:
  - alternating velocities (90/70 off the metric pattern) as velocity jitter;
  - onsets alternating 6 ticks early and late as timing jitter;
  - a constant phrase as flat dynamics;
  - velocity 127 as clipped.

  A smooth crescendo and a strong-weak accent pattern are not reported.
- Every velocity shape on the jittery phrase removes the jitter finding. Every shaped note keeps its pitch and order
  and stays within depth/2 of the phrase mean and within maxShift ticks.
- Requests with different seeds are identical. Notes outside the section are unchanged.
- In a rising section, crescendo outranks diminuendo.
- Bars with locked notes are kept and listed. A locked track or section returns `orch.expr.locked`.
- The approved plan revision equals the dry run.
- Mock commentary is labelled.

Contract: [contracts/expression-api.md](contracts/expression-api.md).
