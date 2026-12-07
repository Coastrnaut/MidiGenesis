# Contract: red-team output files (RP-149)

- `docs/lab/paper/evidence/literature/redteam-C12.json`: one JSON object with the RedteamC12 schema in ../data-model.md; indent=1; UTF-8; LF.
- `docs/lab/paper/evidence/literature/search-log-redteam-C12.jsonl`: one SearchCall object per line.
- `docs/lab/paper/evidence/literature/screening-redteam-C12.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`.
Consumers: RP-129 (C12 argument) must answer every reason's `must_answer` and `audit` finding.
