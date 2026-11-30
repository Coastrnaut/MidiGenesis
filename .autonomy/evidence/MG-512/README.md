# MG-512 Transport state: evidence

Worktree agent run, 2026-11-30, on top of main 403f291. MG-511 is pending. The lead moved the playback phase (MG-512..MG-516) ahead of candidate comparison (MG-497..MG-511), because playback does not depend on it. The divergence is recorded in the spec and the plan.

- `red-phase-build.log`: `test_transport_state` failed to compile (C1083: `midigenesis/core/transport.h` missing). The tests were written before the implementation, which was drafted in the scratchpad and copied in only after this red build.
- `configure.log`, `build-release.log`: Release build (/W4 /WX), with no warnings or errors. Debug is not built in worktrees (lead rule of 2026-11-30).
- `ctest-release-targeted.log`: 12/12 passed. It covers `test_transport_state`, `core.transport_standalone`, `test_transport_service`, `test_studio` (with the new transportOwnership test), `test_composer_workbench` (audition owns the transport, main Play preempts it, the workbench is notified), `test_instrument_preview`, `test_playback_library`, `test_fluidsynth_loader` and `ux.inventory_*`. The widget inventory did not drift, since the feature adds no widgets.
- `ctest-release-regression.log`: 86/86 passed. This is the studio GUI suites plus all `governance.*`, `docs.*` and `core.*` tests in the Release tree, run before convergence task T017. The targeted run above repeated the affected suites after T017.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset, including `core.transport_standalone`.
- `arch-check.log`, `research-check.log`, `round3-research-check.log`: the architecture rules are clean (the transport state lives in mg_core without Qt). Sources S480 and S481 were added.

Scope and honesty notes: every test uses logical playback (`useDevice=false`), so no audio device is opened and nothing about audibility or latency is claimed. Real speaker playback through the studio (`--audio-device`) stays an owner-pending manual check. Transport state is session view state only. It never writes the document, workspace or settings, so it needs no workspace bridge (MG-327).
