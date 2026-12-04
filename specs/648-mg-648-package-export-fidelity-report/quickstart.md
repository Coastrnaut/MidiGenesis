# Quickstart: verify the export report (MG-648)

1. Build: `cmake --build --preset windows-msvc-release -j 8`.
2. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"`
   prints `Total Tests: 2`.
3. Run: `ctest --preset windows-msvc-release -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"` passes.
4. By hand: `build/windows-msvc/Release/midigenesis.exe export tests/fixtures/r6_export/planted.mgproj --dir out/x
   --name planted --no-audio`; read `out/x/planted/export_report.json` and compare with
   `tests/fixtures/r6_export/planted.export_report.json` (see [contracts/export_report.schema.md](contracts/export_report.schema.md)).
