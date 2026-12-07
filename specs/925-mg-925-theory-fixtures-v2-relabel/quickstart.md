# Quickstart: MG-925

1. Build: the agent Ninja Release preset through the build token.
2. `ctest --preset agent-ninja-release -R "^core\.r7_theory_fixtures_v2$"` -> 317 of 317 files byte-identical.
3. `midigenesis_studio_core studio theory fixtures generate --version 2 --root . --out %TEMP%\v2 --json` -> exit 0;
   `fc /b` against tests/r6/theory/fixtures-v2 shows no difference.
