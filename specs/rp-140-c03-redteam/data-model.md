# Data model: RP-140

## SearchLogEntry (search-log-redteam-C03.jsonl, one per line)
`ts` (ISO-8601 UTC), `rp` ("RP-140"), `reason` (C|R1..R4), `source` (openalex|crossref), `query`, `hits` (total
count reported by the index), `screened` (rows screened from this call), optional `preregistered` (false for
supplementary queries).

## ScreeningRow (screening-redteam-C03.csv)
`work_key` (DOI, else arXiv id, else OpenAlex W-id), `title`, `year`, `reason`, `stance`
(opposes|supports|mixed|irrelevant), `decision` (include|exclude), `exclusion_reason` (empty when included).
Unique on (work_key, reason).

## EvidenceItem (redteam-C03.json reasons[].evidence[])
`work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256, locator, method, finding,
quote (<15 words), direct (bool), music_domain (bool), bearing (opposes|mixed|supports), limitations`.

## ReasonVerdict (reasons[])
`reason, negation, opposing_argument, evidence[], audit{missed_contrary, cherry_picking, overstated_links,
directness_disputes, base_rate_comment}, verdict (stands|narrow|concede|drop), proposed_wording, must_answer`.

## RedTeamRecord (top level)
`claim, rp, date, blind_inputs, preregistered_queries{C,R1..R4}, base_rate{C,R1..R4:{screened,opposes,supports,
mixed}}, reasons[], claim_verdict, strongest_counterargument, proposed_claim_wording`.
