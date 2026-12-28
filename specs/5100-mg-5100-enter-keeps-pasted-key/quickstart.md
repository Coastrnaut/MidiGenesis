# Quickstart

Build `mg_studio_tests`, then run offscreen:

```text
ctest --preset agent-ninja-release -R "test_settings_window"
```

Expected: it passes, and the person's own key store isn't touched.

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1, SC-002 | "Replace key" is preset and the window passes Enter on | `enterStoresNoPastedKey` |
| US1.2 | none: the test presses the button with the space key and finds the pasted key in the store | - |
