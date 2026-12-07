# Contract: red-team output files (RP-146)

- `docs/lab/paper/evidence/literature/redteam-C09.json`: one JSON object with the RedteamC09 schema in ../data-model.md; indent=1; UTF-8; LF.
- `docs/lab/paper/evidence/literature/search-log-redteam-C09.jsonl`: one SearchCall object per line.
- `docs/lab/paper/evidence/literature/screening-redteam-C09.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`.
Consumers: RP-126 (C09 argument) must answer every reason's `must_answer` and `audit` finding before it closes.
