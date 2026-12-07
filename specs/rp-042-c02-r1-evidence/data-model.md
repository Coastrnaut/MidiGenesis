# Data model: Evidence C02-R1

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions for
this round are in **bold**.

- **Reason C02-R1** (`reasons[0]` in `lit/C02.json`): id, text, revised_text (unchanged unless forced), status
  (narrowed), links[], contrary[], note, argument_note (4 sentences or fewer), **no_direct_search** (only if no direct
  link survives: list of {source, query, date, returned, outcome}, plus conclusion and closest work).
- **Link** (merged): all scout fields (work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
  access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
  source_url, verdict_proposed, scout), plus **revision: 3** and **merged_from: "scout-music"**, plus
  **verification** {identity_source, identity_ok, sha256_ok, locator_read, notes}.
- **Screening row**: work_key, title, year, stage (full_text), decision (include|exclude), reason (including the
  verification result), claim_reason (C02-R1).
- **Search-log line**: date, source, query, filters, returned, examined, notes.

Uniqueness: one entry per study per reason; alternative IDs (second Zenodo DOI, arXiv) are noted in the link.

States: candidate → verified → merged (awaiting re-review) → counted (after the lead's re-review); or candidate →
dropped (logged).
