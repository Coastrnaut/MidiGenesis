# Quickstart: MG-402

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_responsive|test_responsive_layout|test_professional_mode|test_workspace_switcher|test_dpi_scaling|test_keyboard_action_map" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_responsive
# real-host window renders (Windows platform, not offscreen):
$env:MG_CAPTURE_DIR="docs/round3/ux/screenshots"; $env:QT_QPA_PLATFORM="windows"; $env:QT_SCALE_FACTOR="1.5"
build/windows-msvc/tests/Release/test_responsive_layout.exe capture
```

Expected: `shell_responsive_check: OK`; the Qt suite reports 0 inaccessible critical controls per scale. See the
[contract](contracts/responsive-contract.md).
