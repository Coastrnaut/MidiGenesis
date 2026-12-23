# Quickstart: MG-1310

Build through the build token, then run through the test token:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0024\.|^test_prompt_history_sqlite$|^test_prompt_history_panel$" -j 8
```

Expected:
- The new test passes: after the delete and close, the copies of A in the files equal the draft copies; B is present and
  reusable; a cancelled delete keeps A; the no-draft request leaves 0 copies; the UI-only plant is caught.
- The MG-450 tests pass unchanged. No network, no spend.
