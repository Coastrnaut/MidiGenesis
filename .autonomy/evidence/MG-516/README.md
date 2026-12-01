# MG-516 Track mixer: evidence

Worktree agent run, 2026-11-30, on top of MG-515 (commit fb1c59b).

- `red-phase-build.log`: `test_mixer` failed to compile (C1083, `midigenesis/export/mixer.h` missing). `test_mixer`, `mixer_check` and `test_track_mixer` were written first.
- `configure.log`, `build-release.log`: Release build (/W4 /WX), with no warnings or errors.
- `ctest-release-targeted.log`: 89/89 passed. It covers:
  - `test_mixer`: the 64-combination mute/solo truth table; a solo render sample-identical to the mute render; CC7/CC10 tick-0 song values that survive the MIDI export round trip with muted tracks kept; preview-only values never reaching the project JSON or the exported MIDI
  - `core.mixer_standalone`
  - `test_track_mixer`: names and legend; state text for solo, mute and preview mute; one undo step per song edit and none per preview edit; locked MIDI volume refused; Play renders the preview mix under a new content key; a preview change invalidates the song; an all-preview-muted Play is refused with a message
  - the MG-512..MG-515 suites, `test_export`, `test_core_model`, `regression.*`, `oracle.*`, and all `ux.*`, `governance.*` and `docs.*` tests
  - Existing render and regression outputs are unchanged.
- `ctest-release-regression.log`: 70/70 passed. This is every studio GUI suite plus the `core.*` checks, run after the MainWindow change.
- The first targeted run failed `test_studio` accessibilitySmoke (the new table's corner button was unnamed). This was fixed with the project's `nameTableCornerButton` convention (MG-142) before the logs above.
- The UX inventory was regenerated (191 controls, 16 docks, 25 actions), and the capability map gained 7 rows (`ux-capability-check.log`).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset.
- `arch-check.log`, `research-check.log`: clean. S485 was added, and S150 now also informs MG-516.

Meaning of the controls (also in the panel legend):
- Mute, Solo, MIDI volume (CC7) and MIDI pan (CC10) are song values: saved, one undo step each, and routed through `StudioDocument::apply` (the MG-327 workspace bridge seam).
- CC7 and CC10 are written to exported MIDI. Mute and Solo only affect playback. Standard MIDI export keeps every track, and production export drops muted tracks only with its "exclude muted" option.
- Trim and Preview mute are session-only preview values. They are never saved or exported.
- The original oscillator ignores CC7/CC10, which is not emulated, so existing outputs are unchanged.
- The composer workbench's current-piece audition (MG-512) intentionally renders without the preview mix, for a like-for-like A/B against candidates. Its content key differs, so the transport never confuses the two.

No listening or speaker evidence is claimed.
