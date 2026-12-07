# Contract: red-team output files (RP-144)

- `docs/lab/paper/evidence/literature/redteam-C07.json`: one JSON object with the RedteamC07 schema in ../data-model.md; indent=1; UTF-8; LF.
- `docs/lab/paper/evidence/literature/search-log-redteam-C07.jsonl`: one SearchCall object per line.
- `docs/lab/paper/evidence/literature/screening-redteam-C07.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`.
Consumers: RP-124 (C07 argument) must answer every reason's `must_answer` and `audit` finding before it closes.
