# Contract: red-team output files

1. `docs/lab/paper/lit/redteam-C02.json`: one JSON object matching data-model RedTeamReport; `json.dump(..., indent=1, ensure_ascii=False)`, UTF-8, LF.
2. `docs/lab/paper/lit/search-log-redteam-C02.jsonl`: one SearchLogEntry per line, every search and identity call.
3. `docs/lab/paper/lit/screening-redteam-C02.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`, RFC 4180 quoting.
Invariants: base_rate counts equal CSV counts per reason; every evidence pdf_path exists and its sha256 matches; preregistered_queries equal the spec list.
