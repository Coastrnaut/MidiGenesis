# Quickstart: MG Chart format preview

After implementation (Release build):

1. Core: `ctest --preset agent-ninja-release -R "^core\.chart_format$"` passes (US1-US3, SC-002..004 on inline
   fixtures; source bytes and hash unchanged).
2. CLI: `studio chart format tests/fixtures/chart/funk-002.mgchart funk` prints `"verdict":"identical"`; running it on
   a file and comparing the file's SHA-256 before and after shows no change.
3. MCP: call `chart.format_preview` with the same text; the object equals the CLI output byte for byte (SC-005).
4. Corpus (SC-001/002): with the MG-3574 manifest, the corpus test previews every building chart and reports 0
   expansion mismatches and 0 changes on the second pass.
