# Data model: Evidence C04-R2 (RP-051)

Reuses `specs/rp-001-evidence-round2/data-model.md` and `specs/rp-050-c04-r1-evidence/data-model.md` (merged item
fields, screening row, search-log line, states).

## Reason C04-R2 (after)
- `text`: original (unchanged). `revised_text`: narrowed "untested" clause if HMAS verifies.
- `links`: MetaGPT, Self-collaboration, Whole-Song (counted) + verified Self-Planning, MapCoder, CodePlan, HMAS
  (unreviewed, indirect, `merged_from: "scout-llm"`).
- `contrary`: MAST, Tran and Kiela (unchanged).
- `argument_note`: <= 4 sentences (see research D5).
- `no_direct_search`: `{"date", "queries": [{"source","query","returned","examined","why_not_direct"}], "conclusion"}`
  with >= 6 queries over >= 2 sources; each query also logged in `search-log-C04.jsonl`.
