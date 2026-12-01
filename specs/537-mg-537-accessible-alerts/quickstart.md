# Quickstart: MG-537 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_accessible_alerts|test_studio_autosave|test_composer_session|test_playback_accessibility|test_accessible_naming" -j 16
```

Expected: 0 failures. Manual (owner, MG-540): with Narrator on, cause a save failure and listen.
