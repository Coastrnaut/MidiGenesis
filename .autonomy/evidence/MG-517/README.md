# MG-517 Per-track meters: evidence

Worktree agent run on 2026-11-30 on top of main f15a9bb (the MG-512..516 playback merge).

- `red-phase-build.log`: with `src/export/meters.cpp` and `src/qt/meters.cpp` held out, `test_meters` failed to link
  (LNK2019/LNK1120, 12 unresolved meter symbols) before the implementation existed.
- `configure.log`, `build-release.log`: Release (/W4 /WX), clean.
- `ctest-release-targeted.log`: 21/21 passed (meters, meter service, track mixer, transport, mixer, studio, instrument
  preview/browser, composer workbench).
- `ctest-release-checks.log`: governance, docs, ux, research and arch checks, 66/66 passed. The first run failed
  `ux.inventory_drift` because the mixer gained three named controls. The inventory was regenerated with
  `scripts/ux_inventory.py generate`, and the capability map got the three new rows (`ctest-ux.log` 14/14,
  `ux-capability-check.log`).
- `build-release-converge.log`, `ctest-release-converge.log`: convergence task T021 adds a studio clip latch/reset
  test. 1/1 passed (8/8 functions).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 237/237,
  including `core.meters_standalone`.
- `research-check.log`, `arch-check.log`: S540 was added, S480 was reused (informs extended), and the architecture is clean.

What is observed and what is not: every level comes from samples that were actually rendered, meaning per-track
stems rendered by the same backend, and the master is measured from the exact 16-bit PCM held by the player. Every test
here plays logically, with no audio device, so the meters follow the logical playhead and the tests assert that the
label says so. No device output, speaker or listening result is claimed; the owner's speaker checks are still pending.
Measuring renders one stem per audible track on the GUI thread when the mixer dock is open. Worker rendering is
MG-519.
