# Quickstart: MG-741

Prerequisites: MG-723 and MG-701 on the branch; Release build (agent-ninja-release).

1. Build: the agent build wrapper from CLAUDE.md (`cmake --build --preset agent-ninja-release`).
2. Run: `ctest --preset agent-ninja-release -R "^(core\.r6_critique_match)" --timeout 900`.
   Expected: `r6_critique_match: OK`; planted cases give every label and reason; 0 constructed contradicted or
   unsupported statements labelled supported; the build-tree report equals
   `tests/r6/critique/matcher/validation-report.json` byte for byte.
3. First scored run only: `r6_critique_match_check --root . --out <dir> --write` writes the committed report; a second
   `--write` refuses.
4. Planted manifest mismatch (inside the test): refused with the file named.
See [contracts/matcher-api.md](contracts/matcher-api.md) and [data-model.md](data-model.md).
