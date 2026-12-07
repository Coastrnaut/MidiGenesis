# Contract: red-team output files (RP-151)

Refreshed 2026-12-03 to match the delivered files (see data-model.md).

1. `docs/lab/paper/evidence/literature/redteam-C14.json`: one JSON object with the RedTeamReport fields (data-model.md); indent=1,
   UTF-8, LF; `reasons` has exactly C14-R1..C14-R4; `base_rate` keys R1..R4 with screened/opposes/supports/mixed
   matching the screening CSV (`base_rate_detail` adds irrelevant and included).
2. `docs/lab/paper/evidence/literature/search-log-redteam-C14.jsonl`: one SearchCall per line with `ts`, `rp`, `reason`, `source`,
   `query`, `page`, `hits`, `screened`, `note` (`page` absent only on post-hoc known-item lookups, whose `note` says
   they are not counted). `source` is `crossref`, `datacite` or `hal` as delivered; the planned
   `openalex|crossref|europepmc` enumeration is outdated (OpenAlex HTTP 429 all session, no keyless fallback, no
   Europe PMC call). >= 36 query runs (each page logged as a separate call); delivered: 108 preregistered calls plus
   4 post-hoc lookups.
3. `docs/lab/paper/evidence/literature/screening-redteam-C14.csv`: header `work_key,title,year,reason,stance,decision,exclusion_reason`;
   every exclude has a reason; >= 15 rows per query before per-reason deduplication.
