# Quickstart: DAW sandbox and writer receipt

1. Without REAPER: `ctest --preset agent-ninja-release -R "^daw\.(sandbox_|rp218_fixtures)"`; expected:
   `daw.sandbox_receipt_planted`, `daw.sandbox_runner_planted` and `daw.rp218_fixtures` pass, `daw.sandbox_receipt` is skipped (NOT RUN).
2. Operator, with REAPER installed by the owner: write the fixtures
   (`mg_core_tests daw_rp218_fixtures <dir>`), then
   `cmake -DREAPER=<reaper.exe> -DINPUTS=<dir> -DSANDBOX_ROOT=<root> -P cmake/owner/reaper_sandbox.cmake`.
3. `mg_repo_check daw-sandbox-receipt <root>`: valid receipt, exit 0. Reconfigure with `-DMG_DAW_SANDBOX_ROOT=<root>` to
   make `daw.sandbox_receipt` check it.

## Fail check

To be recorded after implementation.
