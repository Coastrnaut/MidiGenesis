# Quickstart: MG-156 validation

1. `cmake --preset windows-msvc` and `cmake --build --preset windows-msvc-debug`
2. `ctest --preset windows-msvc-debug -R mgl` runs `test_mgl_format` (fixture round-trips, golden canonical text, 1,000 generated plans, idempotence, text/JSON stability, refusals, comments policy, migrations) and `core.mgl_standalone`.
3. Expected: all pass; `reference_plan.loose.mgl` formats to `reference_plan.canonical.mgl` byte for byte; legacy plans migrate to their expected JSON; newer versions are refused.
4. Core-only presets: `windows-msvc-core` configure, `windows-msvc-core-debug` build and test.
