# Equivalence log: MG-926 (studio theory fixtures check | check-definitions | write-manifest)

Run on branch feat/mg-924-926-theory-fixtures at 3a01fe2ce (Windows x64, agent-ninja-release), 2026-12-07.

| Check | Reference | Result |
|-------|-----------|--------|
| check, committed tree, no regeneration | validity.py theory check | pass, no problems |
| check --self-test with regeneration of both splits (studio_core host) | validity.py theory check --self-test | pass, 0 problems, 44 s including the build-token wait (SC-005) |
| planted flipped byte in dev .mid (core test) | validity.py reason | "fixture file changed: dev/cd.dc-chorale-k03min-0199.mid" |
| planted appended byte in a copied tree (CLI) | validity.py reason | outcome fail, "fixture file changed: dev/cd.dc-chorale-k03min-0199.mid" |
| check self test (7 planted defects) | validity.py self_test_check | every case reported |
| check-definitions and its self test (3 cases) | validity.py check-definitions --self-test | pass, every case reported |
| write-manifest | tests/r6/theory/fixtures (manifest.json and 1,605 dev files) | manifest and 1,605 of 1,605 dev files byte-identical |

Tests: core.r7_theory_fixtures_check and cli.r7_theory_fixtures (passed). Inputs: the committed tree and planted
copies only.

Final merge of main: 525262341. Full Release ctest (agent-ninja-release, through the build token) after that merge: 1729 of 1729 passed (8 reported as skipped by their own guards), 3224 s.
