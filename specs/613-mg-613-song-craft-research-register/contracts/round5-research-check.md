# Contract: scripts/round5_research_check.py

```
python -I scripts/round5_research_check.py [--root DIR] [--note PATH] [--register PATH]
python -I scripts/round5_research_check.py --self-test
```

Exit codes: 0 valid, 1 violations, 2 unreadable input. Never touches the network; standard library only.

Rules (each violation prints `ERROR <rule>: <detail>`):

| rule | fails when |
|---|---|
| structure | a required `## ` section is missing: Scope and method; No listening or user research; Lab evidence index; Traceability matrix; Sources added; Limits; Conflicts and open questions |
| coverage | a Round 5 ID MG-612..MG-643 has no matrix row, or has two |
| row | a row has an empty decision, claim, limit or test cell, or a feature ID outside Round 5 |
| evidence | an item is neither a registered source ID nor an existing repository path; or a row has no `docs/lab/` path and no source ID |
| range | a registered source in S1100..S1149 is not cited by any row; or its `informs` lacks a feature whose row cites it; or the feature map entry does not list it; or fewer than 20 new sources |
| lab-index | an index path does not exist under `docs/lab/`, or fewer than 10 rows |
| limits | the Limits section has fewer than 3 bullets |
| fabrication | the no-listening section is missing or a first-person listening/human-research phrase appears |
| hygiene | a user-profile path or a key-shaped string appears |

Success output: `round5 research MG-613: 32/32 features, N rows, N new sources cited, N sources cited, N lab documents, 0 defects`.
Self-test output: `round5 research negative: N/N mutations rejected, 0 failures`.

CTest: `docs.round5_research_mg613` (PASS_REGULAR_EXPRESSION on the success line), `docs.round5_research_negative`.
