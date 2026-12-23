# Quickstart: MG-3308

Build mg_core_tests and mg_qt_tests (token), then
`ctest --preset agent-ninja-release -R "^core\.provider_reference_(import_matrix|import_resolve|archive_roundtrip)$"`.
Expected: 21 cells as research R2, planted substitution caught, archived choice byte-identical and missing on resolve.
