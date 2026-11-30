# Quickstart: MG-221 Composer session UI

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "orch|studio|test_composer_session"
```

Expected results:

- `test_composer_session` passes offscreen with `QT_QPA_PLATFORM=offscreen`. No window or dialog is shown. The suite
  covers:
  - the offline journey from the plan, and from a brief with plan approval;
  - reject and cancel;
  - the mock remote journey with consent denied and with consent granted;
  - accessible names;
  - the studio dock.
- `test_orch_coordination` passes, including the case that cancels while the plan awaits approval.

Contract: [contracts/panel-api.md](contracts/panel-api.md).
