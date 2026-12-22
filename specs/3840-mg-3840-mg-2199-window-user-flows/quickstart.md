# Quickstart: MG-3840

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests mg_qt_tests midigenesis_studio
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(gui\.window_user_flows|gui\.studio_missing_runtime|docs\.user_flows|docs\.failure_paths)$"
```

Expected: all pass; each test function prints its planted case as caught (QINFO lines).

## Evidence

Run 2026-12-21, slot 6, Release Ninja build, test token:
- `gui.window_user_flows` passed (2.6 s). Planted faults caught: W7-43 rehide "panel dockTracks not visible after
  actionShowTracks", W7-47 locked "apply refused: There is no proposal to apply.", W7-54 configured-none "no fallback
  banner", W7-67 stale-preview "accept refused: Not accepted (ws.service.stale)".
- `gui.studio_missing_runtime` passed (31 s): missing Qt DLL exit 0xc0000135; empty plugin folder names the plugin and
  stops at its error box (ended by the test at 30 s); the guide names both messages; the complete program is reported
  "studio started" (planted).
- `docs.user_flows` (19 rows, covered 14, open 5, 6 planted copies refused) and `docs.failure_paths` passed;
  `governance.gate_core_step_dropped_list`, `governance.r7_windows_only_labels`, `governance.interface_index` and
  `governance.r6_test_honesty` passed.
- W7-01 and W7-117 stay open with the measured reasons (proposed splits).
