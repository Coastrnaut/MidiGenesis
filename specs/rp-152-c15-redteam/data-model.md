# Data model: RP-152

## SearchLogEntry (one JSON line)
`ts` (ISO-8601 UTC), `rp` ("RP-152"), `reason` (R1..R4), `source` ("openalex" | "crossref" | "europepmc" | "datacite"), `query`, `hits` (total count reported), `screened` (rows screened from this call; 0 for identity lookups).

## ScreeningRow (CSV)
`work_key, title, year, reason, stance, decision, exclusion_reason`
- stance in {opposes, supports, mixed, irrelevant}; decision in {include, exclude}; exclusion_reason empty iff include.
- unique on (work_key, reason).

## EvidenceItem
`work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256, locator, method, finding, quote (<15 words), direct (bool), music_domain (bool), bearing, limitations`.
Every evidence work_key has a screening row with decision=include for that reason.

## ReasonVerdict
`reason, negation, opposing_argument, evidence[], audit{missed_contrary[], cherry_picking[], overstated_links[], directness_disputes[], base_rate_comment}, verdict in {stands, narrow, concede, drop}, proposed_wording, must_answer`.

## RedTeamReport
`claim, rp, date, blind_inputs[], preregistered_queries{R1..R4}, base_rate{R1..R4:{screened, opposes, supports, mixed}}, reasons[4], claim_verdict, strongest_counterargument, proposed_claim_wording`.
