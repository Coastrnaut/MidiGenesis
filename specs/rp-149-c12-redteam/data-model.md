# Data model: RP-149

- **SearchCall** (JSONL line): `ts` ISO-8601 UTC, `rp`="RP-149", `reason` in C12-R1..R4, `source` in
  {openalex, crossref}, `query` (preregistered text), `hits` (total count reported by source), `screened` (int).
- **ScreenedWork** (CSV row): `work_key` (doi:..., arxiv:..., or openalex:W...), `title`, `year`, `reason`,
  `stance` in {opposes, supports, mixed, irrelevant}, `decision` in {include, exclude}, `exclusion_reason` (empty iff
  include). Unique on (work_key, reason).
- **Evidence** (in redteam JSON): fields per brief: work_key, title, authors, year, venue, doi, arxiv, openalex, url,
  pdf_path, cache_sha256 (hex of the cached file), locator, method, finding (numbers), quote (<15 words), direct (bool),
  music_domain (bool), bearing, limitations. Every evidence work_key appears in the CSV with decision=include.
- **ReasonResult**: reason, negation, opposing_argument, evidence[], audit{missed_contrary, cherry_picking,
  overstated_links, directness_disputes, base_rate_comment}, verdict in {stands, narrow, concede, drop},
  proposed_wording, must_answer.
- **RedteamC12** (top level): claim, rp, date, blind_inputs, preregistered_queries{R1..R4}, base_rate{R1..R4:
  screened/opposes/supports/mixed}, reasons[4], claim_verdict, strongest_counterargument, proposed_claim_wording.
