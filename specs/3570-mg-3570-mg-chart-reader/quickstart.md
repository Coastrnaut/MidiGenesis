# Quickstart: MG Chart reader

Build only the touched targets (BUILD-1000): `mg_core_mgl` and the test runner object for `chart_reader_check`.
Tests are written and compiled now and run in the one full test run at 1,000 features:
`ctest --preset windows-msvc-release -R "^core\.chart_reader$"` (expected `chart_reader_check: OK`).
End-to-end use is through MG-3572: `studio chart parity <manifest>` reads every effective source with this reader.
