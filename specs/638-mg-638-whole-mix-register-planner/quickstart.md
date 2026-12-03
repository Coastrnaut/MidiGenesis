# Quickstart: Whole-mix register planner (MG-638)

Prerequisites: slot configured (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`), Release build.

1. Core checks: `ctest --preset windows-msvc-release -R "core\.register_planner"` and the Qt-free core
   `ctest --preset windows-msvc-core-release -R "core\.register_planner"`. Expect `register_planner_check: OK`
   (collision count equals the analysis metric; fixture plan collisions drop; input unchanged; locks respected;
   determinism).
2. CLI: `build/windows-msvc/Release/midigenesis.exe mgl registers tests/fixtures/mgl/register_planner/crowded.mgl`
   prints per-track suggestions, overlaps and `collisions before=... after=...` with after < before.
   `--out` equal to the input path exits 5 with `registers.same_path`.
3. MCP: `ctest --preset windows-msvc-release -R "mcp"`; the catalogue/interop goldens include `mgl.registers`
   (regenerated with `python -I tests/scripts/mcp_refresh_goldens.py <abs path to midigenesis_mcp.exe> 0.1.0`).
4. Studio: `ctest --preset windows-msvc-release -R "gui\.register_planner"` (offscreen): opening changes nothing;
   Apply makes one undo step whose collisions equal the shown after value; locked track unchanged; stale refused.
5. Lab measurement (read-only):
   `python -I scripts/register_layout_measure.py --cli build/windows-msvc/Release/midigenesis.exe --out out/mg638`
   prints per song collisions before/after for "as written" and "no layout" plans; copy the table to
   `.autonomy/evidence/MG-638/lab-measurement.md`.
