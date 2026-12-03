# Data model: RP-157

- **SearchCall** (JSONL line): `ts` ISO-8601 UTC, `rp`="RP-157", `reason` in {R1,R2,R3,R4,claim}, `source` in {openalex, openalex-id, crossref, datacite-arxiv, europepmc, crossref-title, datacite-title}, `query` string (with page suffix where relevant), `hits` total count reported by the API, `screened` hits seen in this call.
- **ScreeningRow** (CSV): `work_key` (doi:<lowercase DOI> or OpenAlex W-id), `title`, `year`, `reason`, `stance` in {opposes, supports, mixed, irrelevant}, `decision` in {include, exclude}, `exclusion_reason` (empty iff include). Unique on (work_key, reason).
- **EvidenceEntry**: work_key, title, authors, year, venue, doi, arxiv, openalex, url, pdf_path, cache_sha256 (64 hex, recomputable), locator, method, finding (numbers), quote (<15 words), direct (bool), music_domain (bool), bearing, limitations.
- **ReasonAudit**: missed_contrary[], cherry_picking[], overstated_links[], directness_disputes[], base_rate_comment.
- **ReasonResult**: reason, negation, opposing_argument, evidence[], audit, verdict in {stands, narrow, concede, drop}, proposed_wording, must_answer.
- **RedteamC20** (top-level): claim, rp, date, blind_inputs[], preregistered_queries{R1..R4,claim}, base_rate{R1..R4,claim:{screened,opposes,supports,mixed}}, reasons[], claim_level_evidence[] (EvidenceEntry), phase2_inputs[], search_deviation (string), claim_verdict, strongest_counterargument, proposed_claim_wording.
- State: blind (Phase 1) -> unblind (Phase 2); Phase 2 inputs may not be read before the opposing argument drafts exist.
