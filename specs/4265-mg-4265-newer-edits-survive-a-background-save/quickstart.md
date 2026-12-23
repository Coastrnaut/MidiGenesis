# Quickstart: MG-4265

From the slot root, through the token as in CLAUDE.md:

```text
cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests
ctest --preset agent-ninja-release -R "mg4265|workspace_autosave|fault_autosave|studio_autosave" --timeout 900
```

Expected: all pass. The core test prints one line per case and `mg4265_newer_edits_check: OK`.

By hand: another program (the command line, or an AI over MCP) stores a version of the open song. In the window, change a note
and, while the badge says "Saving", another one. Both changes stay in the window, "Save failed" names the reason, and Undo takes
them out.
