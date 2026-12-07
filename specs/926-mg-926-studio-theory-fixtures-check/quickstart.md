# Quickstart: MG-926

1. `ctest --preset agent-ninja-release -R "^(core\.r7_theory_fixtures_check|cli\.r7_theory_fixtures)$"`.
2. `midigenesis_studio_core studio theory fixtures check --root . --self-test --json` -> outcome pass.
3. Flip one byte in a copy of tests/r6/theory/fixtures/dev/*.mid, run `check --root COPY --no-regenerate` -> outcome
   fail, problems include `fixture file changed: dev/<name>`.
