# MG-492 Transcript controls - evidence

Worktree agent run, 2026-11-30, on top of the MG-491 commit. Light-check policy: no Debug build or Debug tests here.

- `configure-red.log`, `red-phase-build.log`: the extended `transcript_vault_core_check` failed to link (LNK2019 for
  every `QueuedTranscriptPort` member, `workspaceExportExclusions` and `exportExclusionReason`) before the ports were
  implemented. The dialog sources (`src/gui/transcript_controls.*`) had already been drafted, before the red build,
  together with `tests/gui/test_transcript_controls.cpp`.
- `configure.log`, `build-release.log`: Release build of the whole tree, /W4 /WX, -j 16, 0 warnings.
- `ctest-release-targeted.log`: 32/32 - `test_transcript_controls`, `core.transcript_vault_standalone`, the MG-485..491
  suites, the workspace suites, factory and entry points, `test_mainwindow*`, and the architecture, workspace-access,
  research and ux governance checks. The first run failed the tab-chain check, because the spin box's internal line
  edit is in the focus chain. The test now skips internal children, and the log is from the rerun after that fix (only
  the test target was rebuilt).
- `ctest-governance-docs.log`: `^(governance|docs)\.` 44/44 after the documentation edits.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: Qt-free core preset (Debug), 0 warnings, 12/12.
- `research-check.log`, `arch-check.log`, `workspace-access-check.log`, `ux-capability-check.log`: script runs (exit 0;
  capability map 0 orphans, 0 stale).
- User-profile path prefixes in the logs were replaced with `%USERPROFILE%`.

These are automated offscreen checks. They are not a screen-reader walkthrough and not user research. The deletion
test uses the real DPAPI cipher for the current Windows user. The candidate row is inserted with raw SQL because
candidate creation comes with MG-363.
