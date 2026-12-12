# Quickstart: MG-1141 (mocks only)

1. Build Release through the build token.
2. `ctest -R "core\.role_fallback_outcomes|test_real_validation_role_outcomes|oracle\.q11_planted"` through the test token.
3. Expect: planted truncations give code `truncated`, one `fallback` event and one warning each, exit code unchanged,
   one provider request per truncated role; the clean run's earlier fields unchanged; Q11 passes the clean planted
   cell and fails every planted fallback, disagreement and missing-field cell.
