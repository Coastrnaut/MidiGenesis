# Status: RP-198 Q10 lineage and the independent note multiset

Date: 2026-12-10 (EST). Base: research/paper 28f76ee28. Writer: research agent (doc-only); not committed by the writer.
Outcome-blind; holdout never touched; nothing built, run, sent or spent.

## Files and hashes (sha256 of the LF bytes)

| File | sha256 |
|---|---|
| docs/lab/research-review-audit/agents-1210b/q9-q11/q10-rule.md | c9348eddadd706390a192686f0e6fc11d15bc1c8a4b0a2d61a78584b8fc1925f |
| docs/lab/research-review-audit/agents-1210b/q9-q11/q10-cases.md | 3c9e94a691afb6529eddb299581cf8233da70149719279ccb594a6dfa59fb955 |

## Counts (scripted tally, count of record)

- Rows: b85r6 13; R7 7 fixtures as 28 variant rows; added 4 (X01 cross-reference, X02 label swap, X03, X04); 4 pilot
  dry-run reports.
- 43 song rows: none 9, model 19, instrument 13, ambiguous 2. Q10 = 1 iff cause none in every row (0 mismatches).
- Every cause class has >= 2 rows.

## Design listing (SC-004)

`agents-1210b/b105/part-1-design-v6.5.md` line 129 at f8ed5578f: "Five origins (`model_direct`,
`model_selected_tool`, `deterministic_expansion`, `native_autonomous`, `silent_fallback`) plus checker status
**unattributed**; only the first three qualify." Quoted in q10-rule §9 with a keep-note for the design writer; design
files not edited (v6.6 is another agent's file).

## Hand recomputation sample (writer)

| Case | Working | Result |
|---|---|---|
| B13 | record missing (step 1 fails); wire proof present | instrument |
| R7-2b | records intact; rebuild = SMF, origin `model_direct` qualifies; sidecar cites the native result (step 3) | instrument |
| R7-3a | records intact; NE5' rejects the other song's tool result, so the rebuild lacks those notes (step 2) | model |
| R7-6c | record missing, no wire `result` (step 1, no proof) | ambiguous |
| X04 | step 2 model (critique revision) plus a sidecar defect | primary model; instrument flag; P04 no-go |

## Checks (quickstart)

1. Both files exist. 2. Hashes match. 3. `grep -c "^## " q10-rule.md` = 10. 4. `grep -c "^| Q10-B"` = 13; R7 rows
for fixtures 1-7 present. 5. Cause counts above (>= 2 each). 6. Scripted consistency: 0 mismatches. 7. Design line
found once (line 129). 8. Checklists: requirements.md 0 unchecked, review.md 0 unchecked.

## Blocked (stay unticked)

- T011: row-by-row comparison with MG-1149's `q10-classifier-report.json` (engineering, not yet built).
- T012: RT PASS by a non-writer reviewer.
