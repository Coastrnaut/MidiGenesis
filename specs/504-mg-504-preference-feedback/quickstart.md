# Quickstart: MG-504 Preference feedback

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.preference_feedback|test_candidate_feedback_sqlite|test_preference_feedback_panel"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.preference_feedback
```

Expected: `preference_feedback_check: OK`; the SQLite and panel tests pass. See
[contracts/preference-feedback.md](contracts/preference-feedback.md).
