# Contract: red-team output files (RP-154)

1. `docs/lab/paper/evidence/literature/redteam-C17.json`: one JSON object with the keys of the brief schema (see data-model.md
   RedTeamReport); indent=1, UTF-8, LF; `reasons` has exactly 4 entries C17-R1..C17-R4; `verdict` in the fixed set.
2. `docs/lab/paper/evidence/literature/search-log-redteam-C17.jsonl`: one SearchCall per line; every preregistered query appears at
   least once per source used; any post hoc query is flagged `"supplementary": "post hoc, not preregistered"`.
3. `docs/lab/paper/evidence/literature/screening-redteam-C17.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`;
   base-rate counts in the JSON equal the counts in this file per reason.
4. Every `pdf_path` exists and its sha256 equals `cache_sha256`; every quote has fewer than 15 words.
