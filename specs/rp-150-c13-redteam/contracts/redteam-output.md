# Contract: red-team output files (RP-150)

1. `docs/lab/paper/evidence/literature/redteam-C13.json`: one JSON object with the RedTeamReport fields (data-model.md); indent=1,
   UTF-8, LF; `reasons` has exactly C13-R1..C13-R4; `base_rate` keys R1..R4 with screened/opposes/supports/mixed
   matching the screening CSV.
2. `docs/lab/paper/evidence/literature/search-log-redteam-C13.jsonl`: one SearchCall per line; >= 36 OpenAlex calls (each query, two
   pages logged as separate calls) plus Crossref calls.
   *Note 2026-12-03 (aligned with the spec's Clarifications and Source deviation):* the ">= 36 OpenAlex calls" term is
   superseded. The first OpenAlex search returned HTTP 429, and no keyless or anonymous OpenAlex call is allowed. The
   log therefore has one OpenAlex line (the 429, `screened` 0). The 36 preregistered queries ran unchanged on Crossref
   (36 calls, `source` `crossref`) and DataCite arXiv (36 calls, `source` `datacite`). Post hoc queries (19 DataCite
   calls) carry `"supplementary": "post hoc, not preregistered"`. The required minimum is one Crossref and one
   DataCite call per preregistered query (>= 72 calls).
3. `docs/lab/paper/evidence/literature/screening-redteam-C13.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`;
   every exclude has a reason; >= 15 rows per query (deduplicated per reason, so per-reason rows >= 15).
