# Quickstart: MG-530 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "pianoroll_accessible_notes|test_layered_roll_accessibility|test_layered_roll|test_accessible_naming" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R pianoroll_accessible_notes
```

Expected: `pianoroll_accessible_notes_check: OK`; QtTest reports 0 failures; the existing layered-roll and naming
tests stay green. Logs go to `.autonomy/evidence/MG-530/`.

Manual (owner, MG-540, not part of this feature's evidence): with Narrator on, focus the roll, press Ctrl+Right and
listen for the cursor note; Narrator item navigation through the note items.
