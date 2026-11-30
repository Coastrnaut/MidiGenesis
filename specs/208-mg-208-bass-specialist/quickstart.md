# Quickstart: MG-208 Bass specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_bass orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_bass|core.orchestration_standalone"
```

Expected:

- A hand-built score reports each of the following in its bar:
  - the register violation,
  - the non-chord tone at a chord change,
  - the flam,
  - the low semitone collision.
- A clean hand-built bass scores 100% register compliance, root share and kick alignment.
- The fixture's reported kick alignment equals an independent recount.
- Every candidate stays inside E1..G2, has no collision and is deterministic.
- Locked first-bar bass notes survive every dry run and the approved proposal.
- A locked bass track or section is refused with `orch.bass.locked`.
- Mock commentary is labelled as not a real model.

Contract: [contracts/bass-api.md](contracts/bass-api.md).
