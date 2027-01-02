# Quickstart: MG-2343

Build mg_core_tests and midigenesis, then:
`ctest --preset agent-ninja-release -R "^mgl\.decompile\.(engines_stated|plan_level_roundtrip)$"`

Expected: 2 tests, all passed.
