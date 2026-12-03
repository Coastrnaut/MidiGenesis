# Data model: RP-144

- **SearchCall** (JSONL line): ts (ISO UTC), rp="RP-144", reason (C07-R1..R4), source (openalex|crossref), query, hits (total count reported by the API), screened (int).
- **ScreenedWork** (CSV row): work_key (OpenAlex W-id or doi:...), title, year, reason, stance (opposes|supports|mixed|irrelevant), decision (include|exclude), exclusion_reason (empty iff include). Unique per (work_key, reason).
- **EvidenceEntry**: work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256 (sha256 of docs/pdf file), locator, method, finding (numbers), quote (<15 words), direct (bool), music_domain (bool), bearing (opposes|mixed|supports), limitations.
- **ReasonResult**: reason, negation, opposing_argument, evidence[], audit{missed_contrary, cherry_picking, overstated_links, directness_disputes, base_rate_comment}, verdict (stands|narrow|concede|drop), proposed_wording, must_answer.
- **RedteamC07** (top level): claim, rp, date, blind_inputs, preregistered_queries{R1..R4}, base_rate{R1..R4:{screened,opposes,supports,mixed}}, reasons[], claim_verdict, strongest_counterargument, proposed_claim_wording.
- Validation: every evidence work_key appears in the CSV with decision include; every logged query is in preregistered_queries.
