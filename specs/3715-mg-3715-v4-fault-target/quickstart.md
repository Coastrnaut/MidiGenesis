# Quickstart: MG-3715

Build: `cmake --build --preset agent-ninja-release --target midigenesis mg_core_tests` (through the build token).

Run the tests: `ctest --preset agent-ninja-release -R "^(analysis\.fault_|cli\.fault_check)"`.

By hand, with the synthetic rules:

```text
midigenesis target score tests/fixtures/target/v1.mgchart --dialect funk --rules resources/target/chart-synthetic-funk.json
midigenesis target check tests/fixtures/target/v1.mgchart tests/fixtures/target/v4-pass.mgchart --dialect funk \
    --rules resources/target/chart-synthetic-funk.json --json
```

Expected: exit 0 and `"verdict": "PASS"`; the gaming fixtures (`v4-*.mgchart`) exit 5 with their codes; a second run
gives the same bytes. Real values: replace the rules file with round 10's (new id and version); no code change.
