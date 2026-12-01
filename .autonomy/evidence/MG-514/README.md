# MG-514 Instrument preview selector: evidence

Worktree agent run, 2026-11-30, on top of MG-513 (commit 8998ded).

- `red-phase-build.log`: `test_instrument_source` failed to compile (C1083, `midigenesis/export/instrument_source.h` missing). The tests in `test_instrument_source`, `instrument_source_check`, `test_fluidsynth_loader` and `test_instrument_preview` were written first, and the implementation was drafted in the scratchpad.
- `configure.log`, `build-release.log`: Release build (/W4 /WX), with no warnings or errors.
- `ctest-release-targeted.log`: 50/50 passed. It covers:
  - `test_instrument_source` (the 8-row decision table, names, rights only from approvals, dedupe and sort)
  - `core.instrument_source_standalone`
  - `test_fluidsynth_loader` (source persistence; the oscillator choice loads no library (module handle check); explicit FluidSynth with an unapproved SoundFont falls back visibly; the approved list from manifests; plus all MG-294 cause tests unchanged)
  - `test_instrument_preview` (selector, banner hidden or shown, rights label and list, oscillator choice invalidates the transport, persistence)
  - the transport, studio and workbench suites, `ux.inventory_*`, and all `governance.*` and `docs.*` tests
- `docs/round3/ux/inventory.{json,md}` were regenerated with `python -I scripts/ux_inventory.py generate --tool build/windows-msvc/Release/ux_inventory.exe`, giving 181 controls (+2: `instrumentSource` and `approvedSoundFonts`). `ux.inventory_drift` passes.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset.
- `arch-check.log`, `threat-check.log`, `research-check.log`: the architecture and threat models are clean (no network code added, nothing downloaded or bundled). Sources S482 and S483 were added.

Honesty notes: FluidSynth behaviour in tests comes from the original substitute library (`fake_fluidsynth`, reported as `2.9.0-mgfake`) and a synthetic SoundFont header. That is never real FluidSynth evidence. Real FluidSynth with a real SoundFont stays the opt-in owner check `real_fluidsynth.render`. SoundFont rights are only what the musician recorded (license and approver), and no legal-clearance claim is made.

Capability map: the first core-preset run (`ctest-core-debug.log`, 221/223) failed `ux.capability_map` and `ux.capability_map_negative` because the 4 new controls had no row in `docs/round3/ux/capability-map.md` (MG-309 orphan check). The rows were added. `ctest-core-debug-rerun.log` (11/11, `ux.*` and the instrument-source check) and the final `ctest-release-targeted.log` (60/60, now including every `ux.*` test) pass.
