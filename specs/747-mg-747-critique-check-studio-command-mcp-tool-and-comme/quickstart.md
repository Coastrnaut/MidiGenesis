# Quickstart: MG-747

1. Build (agent wrapper, agent-ninja-release), then
   `ctest --preset agent-ninja-release -R "^(cli\.r6_critique_check|mcp\.r6_critique_check|core\.r6_commentary_guard)" --timeout 900`
   (3 tests; expected OK lines).
2. By hand: `midigenesis_ws studio critique check --critique tests/r6/critique/check/planted.txt --facts
   tests/r6/critique/check/facts.json --json` -> exit 0, outcome `unsupported_present`, one contradicted statement.
See [contracts/critique-check.md](contracts/critique-check.md) and [data-model.md](data-model.md).
