# Contract: `mg_evidence freeze check|write` (MG-914)

`mg_evidence freeze check [--root DIR] [--json]`
- exit 0: text `frozen: OK`; result {schema `mg.evidence.freeze/1`, action check, outcome ok, entries N, problems []}
- exit 7: text one `error: <problem>` line per problem (freeze.py order and wording); result outcome refused, problems
- exit 3: experiments file unreadable under --root

`mg_evidence freeze write [--root DIR] [--json]`
- exit 0: text the freeze.py messages (`added Exx`, `recorded claim-table rules`, `recorded the multiplicity registry`,
  `recorded the multiplicity registry with the new entries`), one per line, none when unchanged; result {action write,
  outcome written|unchanged, messages, entries N}; frozen.json and multiplicity_registry.json written as freeze.py.
- exit 7: text the single freeze.py refusal line; result outcome refused, messages [line]; files unchanged.

Library (for MG-915): resultPProblems(result, entry, registry) -> [problem] with freeze.py paths and texts.

`mg_evidence freeze result-p RESULT.json --entry Exx [--root DIR] [--registry FILE]` (the tests' selftest step):
- exit 0: no problems; exit 7: one `error: <problem>` line each; result {action result-p, outcome ok|refused, problems}.
Schema: docs/cli/schema/evidence-freeze.schema.json.
