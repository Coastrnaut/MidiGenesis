# Quickstart: MG-4012

Only once the lead names a slot.

1. T002 first: on Linux with de_DE.UTF-8, run AC-1 on the base build (no fix) and keep the log.
2. Build `mg_core`, `midigenesis_ws` and the test targets through the build token (`-j 5`).
3. `ctest -R "core.plain_decimal|cli.numeric_locale|governance.numeric_locale_calls"` through the test token, `--timeout 900`.
   On Windows `cli.numeric_locale` is listed as Skipped by name, never passed.
4. Each plant: apply, its test red with its own failure; revert, green.
