# Data model: RP-145

- **SearchCall** (JSONL line): ts (ISO-8601 UTC), rp="RP-145", reason ("C08-R1".."C08-R4"), source ("openalex"|"crossref"), query, hits (total count reported), screened (int >= 15 unless hits < 15).
- **ScreenedWork** (CSV row): work_key, title, year, reason, stance (opposes|supports|mixed|irrelevant), decision (include|exclude), exclusion_reason (empty iff include). Unique on (work_key, reason).
- **EvidenceItem**: work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256, locator, method, finding, quote (<15 words), direct (bool), music_domain (bool), bearing, limitations.
- **ReasonResult**: reason, negation, opposing_argument, evidence[], audit{missed_contrary, cherry_picking, overstated_links, directness_disputes, base_rate_comment}, verdict (stands|narrow|concede|drop), proposed_wording, must_answer.
- **RedTeam** (root): claim, rp, date, blind_inputs, preregistered_queries{R1..R4}, base_rate{R1..R4:{screened, opposes, supports, mixed}}, reasons[], claim_verdict, strongest_counterargument, proposed_claim_wording.
