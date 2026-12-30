# Quickstart: MG-5331

Build `midigenesis`, `midigenesis_mcp`, `midigenesis_ws` and `mg_core_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_5331|mg_4121|mgl_validate_fix_json|mgl_lint|mg1723|engine_preconditions|place_same"
```

Expected: all pass. The new test is red at the commit "MG-5331 test" (the fault as it was): `ok` is true for the refused plans. At the commit "MG-5331 mend test" both tests of mg_5331 are red for many_warnings
(FR-006).

By hand: write the plan of the test's `kOverlap` into `overlap.mgl` and run `midigenesis mgl validate overlap.mgl --lint --json`. Expected:
`"ok": false`, one finding `mgl.patch.overlap`, exit code 5. The answer is described in [contracts/lint-json.md](contracts/lint-json.md).
