# Analysis: MG-2630

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | HIGH | spec FR-004, contract, T006 | `--against` on the MG-667 row would change its closed params and output schemas (the compare result has a different `realisations` and `metrics` shape than the required MG-667 keys), contradicting "byte-identical, old route" | Moved to its own row `studio analyze seeds-compare`; the MG-667 row, handler and schemas untouched (spec FR-004, contract, plan, tasks T006/T008/T021, quickstart, checklists; fixed) |
| I2 | Inconsistency | MEDIUM | plan Summary/Source vs spec FR-005 | The role tool `evaluate_compare` was in the spec but not in the plan's summary or source list | Plan names src/orchestration/durable_critique.cpp and the role tool (fixed); T011 already covers it |
| U1 | Underspecification | LOW | T011 | The role tool's result may be checked against a strict tool schema | T011 adds the member to the result only; if the role tool has a strict output schema, the implementer adds `sample` there in the same commit (noted here) |
| U2 | Underspecification | LOW | T013 | "stored expectation" for evaluate.compare's earlier members | The expectation is the same call's JSON with `sample` removed, compared with a run of the tool on the same planted project before T010 (captured as a literal in the test) |
| C1 | Coverage | LOW | SC-003 census | The tool census golden may hash output schemas | T014 runs the census tests and regenerates the golden only if needed |

Coverage: 12 FR, 6 SC, 22 tasks; every FR and SC has at least one task (100%). Constitution: clean (Qt-free core,
offline, nothing written, no golden rewritten, privacy). Critical: 0. After the fixes: 0 open findings.
