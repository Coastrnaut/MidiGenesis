# Contract: red-team output files

- `docs/lab/paper/evidence/literature/redteam-C01.json`: one JSON object, keys exactly as RedTeamReport in data-model.md; UTF-8, indent=1, LF line endings; must parse with `json.load`.
- `docs/lab/paper/evidence/literature/search-log-redteam-C01.jsonl`: one JSON object per line with keys ts, rp, reason, source, query, hits, screened.
- `docs/lab/paper/evidence/literature/screening-redteam-C01.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`; RFC 4180 quoting; UTF-8; LF.
- Consumers: RP-118 (C01 argument feature) must answer every finding; the lead's ledger update cites these paths.
