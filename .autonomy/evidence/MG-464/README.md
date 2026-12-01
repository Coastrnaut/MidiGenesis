# MG-464 MGL advanced panel: evidence

Worktree agent run, 2026-12-01. Offline compiler only; no provider involved.

| File | What it shows |
|---|---|
| red-phase.log | `core.mgl_compile_guard` failing against the stub (always allowed) |
| red-phase-gui.log | `test_mgl_advanced_panel` not compiling against the unchanged editor (no second-Apply confirmation) |
| build-release.log | Release build, /W4 /WX |
| ctest-release.log | Targeted Release tests: the feature's two tests, the MG-162/MG-328 MGL editor and workspace suites, studio, UX inventory and capability map, keyboard, focus, naming, accessibility gate, professional mode, governance, docs |
| core-build-release.log, ctest-core-release.log | Qt-free core Release build and tests |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

Notes:
- The MGL editor's Preview button is now labelled "Dry run" (object name unchanged); `docs/round3/ux/inventory.*` were
  regenerated with `scripts/ux_inventory.py generate` for that label and the new accessible descriptions.
- Offscreen automation only; not a screen-reader walkthrough and not user research.
- Personal profile paths in logs are replaced by <user-profile>.
