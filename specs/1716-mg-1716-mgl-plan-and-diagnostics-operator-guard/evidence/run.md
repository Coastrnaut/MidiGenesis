# MG-1716 run evidence

Slot 6, branch feat/r7-g047-mgl, Release (agent-ninja-release), 2026-12-22.

- backlog.cap_0260.ac01_refuse_mgl_format_overwriting_source: Passed. `mgl format P --out P` exits 2 with
  "--out names the input file" for the exact path, `DIR/./plan.mgl`, `DIR/sub/../plan.mgl` and the relative
  `./plan.mgl` (run from the plan's folder); the source bytes stay unchanged; `--out` a new file exits 0.
- backlog.cap_0260.ac02_refuse_patch_beyond_last_section: Passed. A patch at bar 9 of a 4-bar plan gives
  mgl.patch.beyond_song (exit 5, "bar 4"); planted: the patch at bar 2 exits 0 and is caught by the exit-5 check.
- backlog.cap_0260.ac03_refuse_patch_unknown_track_validate: Passed (CLI exit 5 and MCP ok false, mgl.patch.unknown_track).
- New code mgl.patch.beyond_song (new id, no rename or reuse). Goldens: resources/mgl/diagnostics.json gains its row;
  resources/MANIFEST.json mgl.diagnostics sha256 490d214d...6073ed -> 7f9e70e3...d524a3 (shared with MG-2695);
  tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md: 3900 -> 3925 seed variants, patch
  125 -> 150 instances. core.r6_mgl_diag_quality, core.r6_mgl_diag_registry, governance.r6_mgl_diag_registry_fresh: Passed.
