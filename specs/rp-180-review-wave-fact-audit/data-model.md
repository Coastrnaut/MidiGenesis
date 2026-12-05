# Data model: RP-180

## CallRecord (review2/oa-calls.jsonl)
As RP-179 (ts, reviewer, kind, path, status, cost_usd, remaining_usd, pass_total_usd, reason); reviewer buckets
cc|pl|rse|law|daw, everything else "lead+data+verifiers". Never contains the key or the Authorization header.

## CitationHealthRow (review2/citation-health.json `works[]`)
- work_key, title, year_register, ids {doi, arxiv, openalex}, looked_up (bool), not_looked_up_reason,
  oa_type, oa_publication_date, is_retracted (bool|null), cited_by_count, venue_register_type,
  published_location {source, version, doi, url} | null, vor_candidate {id, doi, title, venue, match: accepted|
  needs_check} | null, counted (bool), claims [CXX-Rn], citing {count_total, fetched, recent[] (id, doi, title, year,
  venue, oa_url) up to 5}.
- Summary block: totals, retracted[], vor_found[], vor_needs_check[], recent_citing_seeds[] (work_key, claims, n
  recent), coverage_gaps[] (budget or no id).

## FactCheckEntry (review2/fact-audit-<slice>.json `entries[]`)
- id (<slice>-NNN), section, line, text (under 15 words or paraphrase), kind (number|attributed_finding|
  code_statement|other_fact), source_checked (file#field | path:line@6e97dd06 | lit/CXX.json locator), verdict
  (verified|wrong|unverifiable), correct_value, note; lead_fix (fixed|justified|cited|softened|removed) and fix_note
  added by the lead in review2/fact-fixes.md.

## ReviewerReport (review2/<lens>.json)
As RP-179 ReviewerReport; ids <lens>-NN; prior_status may reference RP-179 objection ids.

## VerificationEntry (lit/review-round16-<lens>.json)
Same schema as review-round15 files; round 16.

## StrengthEntry round 2 (peer-review/claim-strength.md "Round 2 (RP-180)")
claim, round-1 grade, round-2 grade, strongest new objection, answer type, remaining weakness.

## Transitions
candidate -> verified|rejected (round 16) -> counted|contrary entry -> integrated; objection -> answered -> recorded;
fact entry wrong -> fixed|justified (fix log).
