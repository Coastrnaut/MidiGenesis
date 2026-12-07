# Contract: red-team output files (RP-155)

1. `docs/lab/paper/evidence/literature/redteam-C18.json`: one JSON object with the RedTeamReport fields (data-model.md); indent=1,
   UTF-8, LF; `reasons` has exactly C18-R1..C18-R4; `base_rate` keys R1..R4 with screened/opposes/supports/mixed
   matching the screening CSV.
2. `docs/lab/paper/evidence/literature/search-log-redteam-C18.jsonl`: one SearchCall per line (`source` in crossref|datacite|openalex);
   >= 36 queries run, each page logged as a separate call.
3. `docs/lab/paper/evidence/literature/screening-redteam-C18.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`;
   every exclude has a reason; >= 15 rows per query call before per-reason deduplication.
