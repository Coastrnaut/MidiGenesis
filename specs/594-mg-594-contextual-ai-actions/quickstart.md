# Quickstart: MG-594 Contextual AI actions

## Build and test (Release + core Release, at most -j 6)

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -R "core.contextual_actions|test_context_ai_actions" -j 6
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R core.contextual_actions -j 6
```

## Expected

- `contextual_actions_check: OK`: previews write nothing, every action creates candidates waiting in the inbox, main
  unchanged, locked material untouched, provider route only through the mock seam (labelled mock).
- `test_context_ai_actions`: menus in the three editors (keyboard-triggered), toolbar shortcuts, preview then create.

## Manual (owner, optional)

Open a song workspace, select notes in the layered roll, press the Menu key, choose "Regenerate selection", read the
preview, press Create candidate, open Approvals in the AI composer and approve.
