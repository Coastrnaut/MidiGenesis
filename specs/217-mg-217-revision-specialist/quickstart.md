# Quickstart: MG-217 Revision specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_revision orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_revision|core.orchestration_standalone"
```

Expected:

- Critic findings on the MGL fixture yield patches that each regenerate one track window only; an independent recount
  shows no change outside it, a re-localization shows a smaller deviation, and an independent diff equals the
  reported counts.
- Pinning a metric that an accepted patch changes rejects that patch ("regresses <metric>"); no kept patch moves it.
- A note locked inside a patched window survives all patches and the approval; a locked track gets no patch;
  protecting every track gives `orch.revision.infeasible`; track-wide findings are skipped.
- Bad limits, unknown finding ids, a negative tolerance, an unregistered objective and a failed critique are refused;
  an empty critique gives `orch.revision.no_findings`; a proposal stages and approves to exactly the dry run.

Contract: [contracts/revision-api.md](contracts/revision-api.md).
