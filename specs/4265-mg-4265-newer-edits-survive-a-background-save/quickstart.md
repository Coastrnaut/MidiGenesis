# Quickstart: MG-4265

From the slot root, through the token as in CLAUDE.md:

```text
cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests
ctest --preset agent-ninja-release -R "mg4265|workspace_autosave|fault_autosave|studio_autosave" --timeout 900
```

Expected: all pass. The core test prints one line per case and `mg4265_newer_edits_check: OK`.

By hand: open a song in two studio windows. In the first, lock a note, then change the locked note and at once another note.
The second change stays in the window.
