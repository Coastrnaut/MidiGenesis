# Contract: owner CMake scripts and the owner-scripts check

All scripts: `cmake [-D<NAME>=<value> ...] -P cmake/owner/<name>.cmake`. Output lines go to the console (stderr via
message(NOTICE)). Exit codes: 0 ok/dry run, 1 refused or failed, 2 tools not built, 3 remote session refused,
4 skipped (DAW absent).

| Script | Required | Optional (default) | Dry-run last line |
|---|---|---|---|
| reaper_import.cmake | REAPER, JOBS, OUT_DIR | RENDER, TIMEOUT (300, max 300), DRY_RUN | `reaper_import: DRY RUN OK` |
| ableton_import.cmake | ACTION (stage/wait/cleanup), OUT_DIR; stage: INPUTS, PROJECT_DIR | SCRIPT_HOME (Preferences), USER_LIBRARY, LIVE_VERSION (12.4.16), DEFAULT_SET, MODES (session;arrangement), TIMEOUT (1800, max 1800), DRY_RUN | `ableton_import: DRY RUN OK` |
| gpu_console_check.cmake | - | BUILD_DIR (build/windows-msvc), EVIDENCE_ROOT (.autonomy/evidence), FRAMES (60), BUDGET_FRAMES (120), BUDGET_RUNS (3), DRY_RUN | `gpu-console-check: DRY RUN OK` |
| midi_device_check.cmake | - | KIND (physical; physical/virtual), OUTPUT_PORT, INPUT_PORT, LISTEN_SECONDS (20), ROUND_TRIP, OBSERVED, BUILD_DIR, EVIDENCE_ROOT, DRY_RUN | `midi-device-check: DRY RUN OK` |

Absent DAW: `<name>: SKIPPED (<reason>; nothing started)` exit 4. Missing tools: exit 2 with the build command.

## mg_repo_check owner-scripts
- `mg_repo_check owner-scripts [--root DIR] [--files LIST]`: `ERROR <text>` per defect, exit 1; else
  `owner_scripts_check: OK (<n> CMake owner scripts, hyperv-clean-vm.ps1 rules, guides)` exit 0.
- `--self-test`: `owner-scripts self-test: OK (<n> cases)`.

## CTest
- `governance.owner_scripts` pass text `owner_scripts_check: OK`.
- `governance.owner_scripts_selftest` pass text `owner-scripts self-test: OK`.
- `governance.r6_owner_tools_cmake` pass text `owner tools cmake: OK`.
