# Contract: red-team output files (RP-141)

- `docs/lab/paper/evidence/literature/redteam-C04.json`: one JSON object with the RedteamC04 schema in ../data-model.md; indent=1; UTF-8; LF.
- `docs/lab/paper/evidence/literature/search-log-redteam-C04.jsonl`: one SearchCall object per line.
- `docs/lab/paper/evidence/literature/screening-redteam-C04.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`.
Consumers: RP-121 (C04 argument) must answer every reason's `must_answer` and `audit` finding.
