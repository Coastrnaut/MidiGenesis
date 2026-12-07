# Data model: Evidence C10-R4

Base schema: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`. Additions for
this round are in **bold**.

- **Reason C10-R4** (`reasons[3]` in `lit/C10.json`): id, text, revised_text (unchanged unless contradicted; any change logged in wording_log), removed_links (kept), status (narrowed), links[],
  contrary[], note, argument_note (4 sentences or fewer), **argument_note_revision** (3 → 4). No `no_direct_search`
  (a counted direct link exists).
- **Link** (merged): all scout fields (work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
  access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
  source_url, verdict_proposed, scout), plus **revision: 3**, **merged_from: "scout-sys"**, **music_domain: false**
  (unless the text shows music), and **verification** {identity_source, identity_ok, sha256_ok, locator_read, notes}.
- **Contrary entry**: none expected from the scouts; a candidate whose verified finding limits the reason moves here
  with a `bearing` (FR-005), and the move is logged.
- **Clause tag**: each merged link's `entailment` begins with the clause it supports: content | store exposed |
  default retention.
- **Screening row**: work_key, title, year, stage (full_text), decision (include|exclude), reason (with verification
  result and "RP-077"), claim_reason (C10-R4).
- **Search-log line**: date, source, query, filters, returned, examined, notes (tagged RP-077).

Uniqueness: one entry per study per list per reason; alternative IDs (arXiv of a published work) noted in the entry.

States: candidate → verified → merged (awaiting re-review) → counted (after the lead's re-review); or candidate →
dropped (logged).
