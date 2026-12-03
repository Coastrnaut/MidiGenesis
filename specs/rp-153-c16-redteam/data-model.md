# Data model: RP-153

- **SearchCall**: ts (ISO UTC), rp ("RP-153"), reason (C16-R1..R4), source (crossref|datacite|openalex|known-item),
  query, hits (total reported by source), screened (items taken), optional page/note.
- **ScreenedWork**: work_key (doi:... or arxiv:...), title, year, reason, stance (opposes|supports|mixed|irrelevant),
  decision (include|exclude), exclusion_reason (required when exclude). Unique per (work_key, reason).
- **EvidenceEntry**: work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256, locator,
  method, finding, quote (<15 words), direct (bool), music_domain (bool), bearing, limitations.
- **ReasonAudit**: missed_contrary[], cherry_picking[], overstated_links[], directness_disputes[], base_rate_comment.
- **RedTeamReport**: claim, rp, date, blind_inputs, preregistered_queries{R1..R4}, base_rate{R1..R4}, reasons[]
  (reason, negation, opposing_argument, evidence[], audit, verdict, proposed_wording, must_answer), claim_verdict,
  strongest_counterargument, proposed_claim_wording.
