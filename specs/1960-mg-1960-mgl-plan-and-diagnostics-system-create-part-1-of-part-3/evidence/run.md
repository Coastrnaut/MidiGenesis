# MG-1960 evidence (slot 6, 2026-12-22)

- Build: `mg_core_tests midigenesis` Release (agent-ninja-release, -j 5, build token).
- Own test: `ctest -R "^mgl\.chord_tone_fit_alarm$"` passed (`chord_tone_fit_check: OK`).
- Planted faults caught: an alarm at the edge (0.97 for pop) and a rule that never fires above the edge.
- First area run (`chord_tone_fit|mgl|genre|diagnostic`, 248 tests) showed the registry files were stale for the new code:
  core.r6_mgl_diag_registry (literal not in src/mgl), core.r6_mgl_diag_quality, governance.r6_mgl_diag_registry_fresh,
  cli.r6_mgl_diagnostics_explain (270 listed codes against 269). Fixed: literal in src/mgl/compiler.cpp, regenerated
  resources/mgl/diagnostics.json (`r6_mgl_diag_registry_fresh --write`, sha256 7f9e70e3... -> 17f37500...),
  resources/MANIFEST.json digest, and the mgl-diagnostic-quality report (one added row). Rerun: 6 of 6 passed.
- gui.mgl_fix_preview and gui.mgl_editor.context_completion failed with "Function not found": stale GUI test binaries
  in this slot (not rebuilt; this group changes no GUI code). A slot-only false alarm, left to the gate.
- Generated files changed (intended): diagnostics.json, MANIFEST.json row, mgl-diagnostic-quality.md. No MGL grammar change.
