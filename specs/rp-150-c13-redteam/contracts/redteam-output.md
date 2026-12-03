# Contract: red-team output files (RP-150)

1. `docs/lab/paper/lit/redteam-C13.json`: one JSON object with the RedTeamReport fields (data-model.md); indent=1,
   UTF-8, LF; `reasons` has exactly C13-R1..C13-R4; `base_rate` keys R1..R4 with screened/opposes/supports/mixed
   matching the screening CSV.
2. `docs/lab/paper/lit/search-log-redteam-C13.jsonl`: one SearchCall per line; >= 36 OpenAlex calls (each query, two
   pages logged as separate calls) plus Crossref calls.
3. `docs/lab/paper/lit/screening-redteam-C13.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`;
   every exclude has a reason; >= 15 rows per query (deduplicated per reason, so per-reason rows >= 15).
