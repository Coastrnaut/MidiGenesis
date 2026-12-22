# Quickstart: MG-3304

Build mg_core_tests (token), then
`ctest --preset agent-ninja-release -R "^core\.studio_provider_exit_table_(contract|runs|census)$"`.
Expected: three passes; runs reaches exits 0 2 3 4 7 8 9 10; census reports 0 undocumented literals.
