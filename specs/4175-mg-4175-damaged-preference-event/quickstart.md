# Quickstart: MG-4175

After the combined build (targets preference_feedback_check and the GUI test program):

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
ctest --preset agent-ninja-release -R "^(core\.preference_feedback|core\.preference_loop|core\.section_preference|test_preference_feedback_panel|test_mg4175_damaged_preference)$"
```

Expected: all pass. Planted check: make the scan fail at the first damaged entry again; test_mg4175_damaged_preference
and core.preference_feedback fail.
