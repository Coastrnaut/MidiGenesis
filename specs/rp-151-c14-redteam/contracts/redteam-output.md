# Contract: red-team output files (RP-151)

1. `docs/lab/paper/lit/redteam-C14.json`: one JSON object with the RedTeamReport fields (data-model.md); indent=1,
   UTF-8, LF; `reasons` has exactly C14-R1..C14-R4; `base_rate` keys R1..R4 with screened/opposes/supports/mixed
   matching the screening CSV.
2. `docs/lab/paper/lit/search-log-redteam-C14.jsonl`: one SearchCall per line (`source` in openalex|crossref|europepmc);
   >= 36 query runs (each page logged as a separate call).
3. `docs/lab/paper/lit/screening-redteam-C14.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`;
   every exclude has a reason; >= 15 rows per query before per-reason deduplication.
