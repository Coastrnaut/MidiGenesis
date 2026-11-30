# Quickstart: MG-213 Transition specialist

```powershell
cmake --build --preset windows-msvc-release --target test_orch_transition orchestration_core_check
ctest --preset windows-msvc-release -R "test_orch_transition|core.orchestration_standalone"
```

Expected:

- A three-section fixture reports two boundaries, each with its bar, energy change, devices and harmonic connection.
- Hand-built scores show each device and problem at its boundary bar:
  - an abrupt energy jump;
  - a fill;
  - a pickup;
  - a one-beat general pause;
  - G to C (dominant);
  - C to F# minor (harmonic gap);
  - a hanging note;
  - an out-of-register note.
- Fill and pickup candidates are confirmed as their device. Each candidate is checked by an independent recount:
  - zero out-of-range window notes;
  - zero changed notes outside the window;
  - the planned engine is restored.
- The first section, an unknown device, or a device unsuited to the track returns `orch.tr.bad_request`.
- Locks and proposals behave as for the other specialists, and the mock commentary is labelled.

Contract: [contracts/transition-api.md](contracts/transition-api.md).
