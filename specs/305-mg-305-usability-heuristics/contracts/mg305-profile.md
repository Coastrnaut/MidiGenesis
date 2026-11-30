# Contract: MG-305 profile of scripts/round3_research_check.py

`python -I scripts/round3_research_check.py --feature MG-305` prints
`round3 research MG-305: OK (N findings, 18/18 heuristics assessed, M sources cited)` or `ERROR MG-305 ...` lines.
Common rules as in specs/304-mg-304-human-ai-guidelines/contracts/round3-research-check.md, plus required sections
`## Heuristic coverage`, `## Findings`, `## Positive observations`, required sources S313, S315, S316, S317, and the
Method section must mention the evaluator count ("one evaluator") and the reviewed revision (40-hex or 7+-hex id).
