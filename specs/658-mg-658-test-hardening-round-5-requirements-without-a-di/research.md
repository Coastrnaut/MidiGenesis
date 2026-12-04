# Research: Test hardening for Round 5 requirements without a direct test (MG-658)

## R1 Which requirements are in scope

- Decision: RP-173 top-10 items 2, 3, 4, 5, 8, 9 and 10 (MG-621 FR-020; MG-641 FR-006, SC-005; MG-631 FR-012; MG-615
  FR-005/FR-006; MG-638 FR-009; metric_expressive and metric_groove known answers).
- Rationale: the R6-251 prompt; items 1 (MG-642 FR-015) and 6 (MG-643 FR-010) are proposal T1 and T6, a Round 5 chore.
- Alternatives: items 7 (MG-619 FR-016, offline lint) is structural (the check links only mg_core and runs in the
  core-only preset); not in the R6-251 test list, left out.

## R2 How a test is shown to be direct

- Decision: mutation by hand ("planted defect"): edit the guarded code or committed fixture in the slot, build, run the
  test, record the failure, revert, run again.
- Rationale: the clarification (Q2); a test that still passes with the defect is not direct.
- Alternatives: committed mutation switches in product code (rejected: product source must not change); a mutation
  framework (none available for MSVC here, and out of scope).

## R3 Independent expected values for descriptor families

- Decision: a Python re-implementation of the registry formula strings computes the expected values, stored with a
  derivation text in JSON fixtures; the C++ test compares within 1e-9.
- Rationale: the existing tests/unit/test_metric_*.cpp check properties and the regression fixture pins whole-song
  values; neither gives a value computed independently from the documented formula on a small case.
- Alternatives: literal constants in the C++ test (harder to audit); the existing oracle tests/oracles/
  metric_family_oracle.py (covers other inputs; reusing it would couple the new test to an existing oracle).

## R4 Where the mock label lives

- Decision: check every core output form: decisions and their JSON, stored request and result events, history,
  flip-statistics rows and their JSON, the flip report, recorded synthetic verdicts.
- Rationale: MG-631 FR-012 "everywhere they are reported"; the CLI text form is pinned by cli.judge_flip_mock.

## R5 MCP bound error

- Decision: the registry validates arguments against the declared input schema before the handler runs and returns
  an error whose text starts with `mcp.tool.invalid_arguments`, with `{"errors":[{path,message}]}`.
- Rationale: read from the registry's call path; this is the documented code for every tool (MG-199).

## R6 Oracle regeneration

- Decision: `mg_core_tests round5_journeys_check <fixtures> --write-oracles <dir>` writes the five in-process oracles;
  `tests/scripts/round5_cli_journey.py WS FIXTURES WORK --write-oracles DIR` writes the process oracle.
- Rationale: the documented commands of specs/641.../quickstart.md.
