# Data model: RP-156

- **SearchCall** (JSONL line): `ts` (ISO-8601 UTC), `rp`="RP-156", `reason` (R1..R4), `source` (crossref | datacite |
  openalex), `query`, `hits` (total reported by the source), `screened` (records returned and screened), optional
  `note`, optional `supplementary`.
- **ScreenedWork** (CSV row): `work_key` (doi:<lowercase DOI>), `title`, `year`, `reason`, `stance`
  (opposes|supports|mixed|irrelevant), `decision` (include|exclude), `exclusion_reason` (empty only for include).
  Unique on (work_key, reason).
- **EvidenceEntry**: work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256, locator,
  method, finding, quote (<15 words), direct (bool), music_domain (bool), bearing, limitations. Every include row in
  the CSV has exactly one EvidenceEntry under its reason.
- **ReasonResult**: reason, negation, opposing_argument, evidence[], audit{missed_contrary, cherry_picking,
  overstated_links, directness_disputes, base_rate_comment}, verdict (stands|narrow|concede|drop), proposed_wording,
  must_answer.
- **RedTeamReport**: claim, rp, date, blind_inputs, preregistered_queries, base_rate, reasons[], claim_verdict,
  strongest_counterargument, proposed_claim_wording.
