# Contract: guide_facts_check.py additions for MG-576

`python -I scripts/guide_facts_check.py --guide privacy-security` -> `guide facts privacy-security: OK (...)`.

All MG-575 rules apply (see specs/575-mg-575-ai-composer-guide/contracts/guide-facts-check.md), plus:

- `threat`: the `## Threat model alignment` table exists with header `Threat | What could go wrong | Tests`; every
  row's ID exists in the register; every backticked test in Tests is in that threat's register mitigations; every
  required ID (register IDs >= T26, and T09, T10, T11, T25) has a row.
- `retention`: no line contains a retention-promise phrase ("permanently deleted", "permanently erased", "completely
  erased", "cannot be recovered", "no copies remain", "no copy remains", "gone forever", "securely erased", "erased
  everywhere", "deleted everywhere") unless it also contains "not", "can remain", "may remain" or "cannot reach".

Self-test mutations added: unknown threat ID row, test not in the register for that threat, a required threat row
removed, a retention promise line.

## threat_check.py change

`registered_tests` also reads `tests/*.cmake`, collects `mg_add_qtest(<name>` names, and maps stems of
`tests/workspace_qt/test_*.cpp` for `stem::function`. Output and exit codes unchanged.
