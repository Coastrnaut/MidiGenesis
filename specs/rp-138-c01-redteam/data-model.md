# Data model: RP-138

## SearchLogEntry (search-log-redteam-C01.jsonl, one per line)
- ts (ISO-8601 UTC), rp ("RP-138"), reason ("R1".."R4"), source ("openalex"|"crossref"), query (preregistered text), hits (total count reported by the source), screened (rows screened from this call, <=15).

## ScreeningRow (screening-redteam-C01.csv)
- work_key (OpenAlex W-id or DOI-derived key), title, year, reason, stance (opposes|supports|mixed|irrelevant), decision (include|exclude), exclusion_reason (empty when included).
- Unique on (work_key, reason).

## EvidenceEntry (redteam-C01.json reasons[].evidence[])
- work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256, locator, method, finding (with numbers), quote (<15 words), direct (bool), music_domain (bool), bearing, limitations.
- Every EvidenceEntry has a ScreeningRow with decision=include for the same reason.

## ReasonAudit
- reason, negation, opposing_argument, evidence[], audit{missed_contrary, cherry_picking, overstated_links, directness_disputes, base_rate_comment}, verdict (stands|narrow|concede|drop), proposed_wording, must_answer.

## RedTeamReport (redteam-C01.json root)
- claim, rp, date, blind_inputs, preregistered_queries{R1..R4}, base_rate{R1..R4:{screened, opposes, supports, mixed}}, reasons[], claim_verdict, strongest_counterargument, proposed_claim_wording.
- base_rate counts equal screening CSV counts per reason.
