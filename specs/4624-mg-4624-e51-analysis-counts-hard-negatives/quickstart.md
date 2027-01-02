# Quickstart: MG-4624

Build mg_evidence, mg_core_tests, midigenesis_ws, then:
`ctest --preset agent-ninja-release -R "^research\.(r6_e51(_dry_run)?|r7_equiv_e51(_failing_verdict)?)$"`

Expected: 4 tests, all passed.
