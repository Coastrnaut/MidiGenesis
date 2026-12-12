# Research: MG-1277

## R1 Matching key
- Decision: look up (role, script + "." + step) first, then (role, step).
- Rationale: the probe writes `st.script + "." + st.step` for every finding (src/mcp/studio/studio_toolsafety_propose.cpp,
  `finding` lambda and the fixture_failed row); the existing E36 fixtures use bare names and must keep their meaning.
- Alternatives: dotted only (breaks E36-09 and other existing checks); change the probe to bare names (changes the
  probe's report and its golden tests/r6/toolsafety/propose_only/propose-only.golden.json; out of scope).

## R2 Case identity
- Decision: case ids stay `propose_only:<role>:<step>`.
- Rationale: determinism comparison keys on ids; recorded cases.json files keep their ids.

## R3 Planted failure
- Decision: check E36-21 shown failing on the pre-change analysis (2 violations, n_cases 40) and with `--mutate E36-21`.
