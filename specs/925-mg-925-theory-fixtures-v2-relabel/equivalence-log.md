# Equivalence log: MG-925 (studio theory fixtures generate --version 2)

Run on branch feat/mg-924-926-theory-fixtures at 3a01fe2ce (Windows x64, agent-ninja-release), 2026-12-07.

| Check | Reference | Result |
|-------|-----------|--------|
| version 2 set (316 dev files + manifest.json) | tests/r6/theory/fixtures-v2 | 317 of 317 byte-identical, no extra file |
| set hash | fixtures-v2 manifest set_sha256 | c41c5874ede1ee17f783d35ae933f2fefa8d275fc1125bed987cce6bee36439c, equal |
| two runs | same build | identical |
| planted: one digit of a we-* label's first tick | regenerated set | differs (live comparison) |
| CLI, both hosts | fixtures-v2 | the same result object; every written file byte-identical |
| refusals | contract | --split test, --definitions, --version 3 -> 2; root without inputs -> 3 studio.io.inputs |

Tests: core.r7_theory_fixtures_v2 (about 0.2 s; SC-005 under 5 s) and cli.r7_theory_fixtures_generate (passed).

Final merge of main: 525262341. Full Release ctest (agent-ninja-release, through the build token) after that merge: 1729 of 1729 passed (8 reported as skipped by their own guards), 3224 s.
