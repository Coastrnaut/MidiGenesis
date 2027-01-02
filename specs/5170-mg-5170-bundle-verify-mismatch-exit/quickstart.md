# Quickstart: MG-5170

Build mg_evidence, mg_core_tests, then:
`ctest --preset agent-ninja-release -R "^(governance\.r6_bundle_verify|evidence\.(r7_bundle|r7_release|run_all_.*|bundle_schema_shapes)|research\.r7_evidence_slim)$"`

Expected: all passed. The run-all tests are several.
