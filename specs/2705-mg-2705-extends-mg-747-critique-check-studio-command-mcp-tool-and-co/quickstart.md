# Quickstart: critique check sources

```text
midigenesis_ws studio critique check --critique tests/r6/critique/check/planted.txt --facts tests/r6/critique/check/facts.json --sources --json
midigenesis_ws studio critique rates --labelled tests/r6/critique/validation_set/statements.jsonl --facts tests/r6/critique/validation_set/facts.json --json
ctest -R "critique_evidence|critique_rates|critique_sources|agent_findings|r6_critique|r6_commentary_guard"
```

Expected: every matched statement names its fact and place; the rates on the 600 statements are 0 of 200, 0 of 200 and 0 of 400;
the MG-747 tests pass unchanged. ([contract](contracts/critique-sources.md), [data model](data-model.md))

## Results

Filled in during implementation.
